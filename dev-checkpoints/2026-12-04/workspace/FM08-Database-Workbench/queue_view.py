"""Queue-only GUI on the shared index/validator; no native editor writes."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import json
from pathlib import Path
import tkinter as tk
from tkinter import ttk, messagebox
import uuid
import player_index as pi
import uid_queue as uq
import relation_index as ri
import team_identity as ti
import duplicate_decisions as dd


def relation_preview(index,uid,as_of,source_files,teams=None):
    result=ri.inspect(index,uid,as_of,source_files)
    return ti.annotate_preview(result,teams,source_files) if teams else result


class QueueView:
    def __init__(self,root,queue_path,decision_actor='USER_GUI_UID_SELECTION',relations=None,as_of=None,teams=None):
        self.root=root;self.path=Path(queue_path).resolve()
        self.queue=json.loads(self.path.read_text(encoding='utf-8'));uq.validate_queue(self.queue)
        self.decision_actor=decision_actor
        self.relations=relations;self.as_of=as_of
        if teams and not relations:raise ValueError('TEAM diagnostics require a bound relation index')
        self.teams=teams
        self.pool=ThreadPoolExecutor(max_workers=1);self.job=None;self.callback=None
        root.title('FM08 — kolejka aktualizacji / UID');root.geometry('1100x700')
        self.status=tk.StringVar(value='Gotowe. Wskazanie UID nie zatwierdza transferu.')
        self.query=tk.StringVar();self.uid=tk.StringVar()
        ttk.Label(root,text=self.queue['index']['source']).pack(anchor='w',padx=12,pady=8)
        self.actions=ttk.Treeview(root,columns=('tm','event','bucket','uid','status'),show='headings',height=9)
        for key,title in zip(self.actions['columns'],('TM gracza','Zdarzenie','Rodzaj kolejki','UID FM','Tożsamość')):
            self.actions.heading(key,text=title);self.actions.column(key,width=150)
        self.actions.pack(fill='x',padx=12)
        self.actions.bind('<<TreeviewSelect>>',self.selected_action)
        search=ttk.Frame(root);search.pack(fill='x',padx=12,pady=8)
        ttk.Label(search,text='Nazwisko lub UID').pack(side='left')
        entry=ttk.Entry(search,textvariable=self.query);entry.pack(side='left',fill='x',expand=True,padx=8)
        entry.bind('<Return>',lambda e:self.search())
        ttk.Button(search,text='Szukaj',command=self.search).pack(side='left')
        self.players=ttk.Treeview(root,columns=('uid','first','last','common','dob','names','duplicate'),show='headings',height=8)
        for key,title in zip(self.players['columns'],('UID','Imię','Nazwisko','Nazwa boiskowa','Data FM','Referencje imion','Decyzja o duplu')):
            self.players.heading(key,text=title);self.players.column(key,width=145)
        self.players.pack(fill='both',expand=True,padx=12)
        self.players.bind('<<TreeviewSelect>>',self.selected_player)
        panel=ttk.Frame(root);panel.pack(fill='x',padx=12,pady=8)
        ttk.Label(panel,text='UID dla wybranego zdarzenia').pack(side='left')
        ttk.Entry(panel,textvariable=self.uid,width=18).pack(side='left',padx=8)
        ttk.Button(panel,text='Kopiuj UID',command=self.copy_uid).pack(side='left')
        ttk.Button(panel,text='Zapisz wskazanie UID',command=self.assign).pack(side='left',padx=8)
        if relations:
            if not as_of:raise ValueError('Relation preview needs explicit FM calendar date')
            ttk.Button(panel,text='Klub / kontrakt / wypożyczenie',command=self.preview_relations).pack(side='left')
        ttk.Label(root,text='Zdarzenie źródłowe — właściciel, daty i warunki wymagają osobnej kontroli:').pack(anchor='w',padx=12)
        self.details=tk.Text(root,height=6,wrap='word');self.details.pack(fill='x',padx=12)
        ttk.Label(root,textvariable=self.status,wraplength=1050).pack(fill='x',padx=12,pady=8)
        self.refresh();root.protocol('WM_DELETE_WINDOW',self.close)

    def refresh(self):
        for item in self.actions.get_children():self.actions.delete(item)
        for a in self.queue['actions']:
            self.actions.insert('', 'end',iid=a['action_id'],values=(a['player_tm_id'],a['event_id'],a['source_bucket'],a['fm_uid'] or '',a['identity_status']))

    def selected_action(self,event=None):
        selected=self.actions.selection()
        if not selected:return
        action=next(a for a in self.queue['actions'] if a['action_id']==selected[0])
        self.uid.set(str(action['fm_uid'] or ''))
        self.details.configure(state='normal');self.details.delete('1.0','end')
        self.details.insert('1.0',json.dumps(action['source_event'],ensure_ascii=False,indent=2))
        self.details.configure(state='disabled')

    def selected_player(self,event=None):
        selected=self.players.selection()
        if selected:self.uid.set(selected[0])

    def copy_uid(self):
        self.root.clipboard_clear();self.root.clipboard_append(self.uid.get())

    def submit(self,work,callback):
        if self.job:return
        self.status.set('Sprawdzam dane…');self.callback=callback;self.job=self.pool.submit(work)
        self.root.after(100,self.poll)

    def poll(self):
        if not self.job.done():self.root.after(100,self.poll);return
        job,callback=self.job,self.callback;self.job=None
        try:callback(job.result())
        except Exception as error:self.status.set(str(error));messagebox.showerror('Kolejka UID',str(error),parent=self.root)

    def search(self):
        query=self.query.get().strip()
        def show(rows):
            for item in self.players.get_children():self.players.delete(item)
            for p in rows:
                decision=dd.classify(self.queue.get('duplicate_policy'),p)
                labels={'REJECTED_DUPLICATE':'Wycofany dubel → '+str(decision['retained_uid']),
                        'HISTORICAL_IDENTITY_REVIEW':'Para do wyjaśnienia — referencje imion',
                        'RETAINED_PROFILE':'Zachowany profil'} if decision else {}
                label=labels[decision['status']] if decision else ''
                self.players.insert('','end',iid=str(p['uid']),values=tuple(p[k] for k in ('uid','first_name','last_name','common_name','birth_date_fm','name_status'))+(label,))
            self.status.set(f'Wyniki: {len(rows)} (maksymalnie 100).')
        self.submit(lambda:pi.find(self.queue['index']['path'],query,100),show)

    def assign(self):
        selected=self.actions.selection()
        if not selected:messagebox.showinfo('UID','Wybierz zdarzenie.',parent=self.root);return
        try:uid=int(self.uid.get())
        except ValueError:messagebox.showerror('UID','Wpisz liczbowy UID.',parent=self.root);return
        action=selected[0];queue_path=self.path
        def work():
            token=uuid.uuid4().hex
            inputs=queue_path.parent/('gui-uid-'+token+'.csv')
            output=queue_path.parent/('gui-queue-'+token+'.json')
            with inputs.open('x',encoding='utf-8',newline='') as f:
                writer=csv.writer(f,delimiter=';');writer.writerow(['action_id','UID']);writer.writerow([action,uid])
            result=uq.resolve(queue_path,inputs,output,self.decision_actor)
            return output,result
        def show(result):
            self.path,self.queue=result;self.refresh()
            self.status.set('Zapisano nową wersję kolejki: '+str(self.path))
        self.submit(work,show)

    def preview_relations(self):
        try:uid=int(self.uid.get())
        except ValueError:messagebox.showerror('UID','Wpisz liczbowy UID.',parent=self.root);return
        def show(result):
            self.details.configure(state='normal');self.details.delete('1.0','end')
            self.details.insert('1.0',json.dumps(result,ensure_ascii=False,indent=2));self.details.configure(state='disabled')
            self.status.set('Podgląd relacji — bez zgody na zapis. Do sprawdzenia: '+str(len(result['review_reasons'])))
        self.submit(lambda:relation_preview(self.relations,uid,self.as_of,self.queue['index']['source_files'],self.teams),show)

    def close(self):
        if self.job:messagebox.showinfo('Kolejka','Poczekaj na zakończenie bieżącej kontroli.',parent=self.root);return
        self.pool.shutdown(wait=False);self.root.destroy()


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--queue',required=True)
    p.add_argument('--relations');p.add_argument('--as-of');p.add_argument('--teams');a=p.parse_args()
    root=tk.Tk()
    try:QueueView(root,a.queue,relations=a.relations,as_of=a.as_of,teams=a.teams)
    except Exception:
        root.destroy();raise
    root.mainloop()


if __name__=='__main__':main()
