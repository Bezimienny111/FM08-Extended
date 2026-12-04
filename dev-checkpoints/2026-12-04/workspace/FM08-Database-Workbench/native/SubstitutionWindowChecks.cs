using System;
using System.Threading;
using Fm08Workbench;

class SubstitutionWindowChecks {
 static int checks;
 static WindowScope Scope(int team=1139) { return new WindowScope(1,100,1900000001,team); }
 static void Need(bool ok,string why) { checks++;if(!ok)throw new Exception(why); }
 static WindowResult Apply(SubstitutionWindowCore c,int e,int s,int count=1,WindowInterval interval=WindowInterval.InPlay) {
  return c.Execute(Scope(),e,s,interval,count,delegate { return true; });
 }
 static void Main() {
  var c=new SubstitutionWindowCore(Scope());
  Need(Apply(c,1,10,2)==WindowResult.Applied,"two substitutions same batch");
  Need(c.Snapshot().UsedWindows==1&&c.Snapshot().UsedSubstitutions==2,"batch consumes one window");
  Need(Apply(c,2,20)==WindowResult.Applied&&Apply(c,3,30)==WindowResult.Applied,"three windows");
  Need(Apply(c,4,30)==WindowResult.Applied,"finish last window with another individual change");
  Need(c.Snapshot().UsedWindows==3&&c.Snapshot().UsedSubstitutions==5,"five total");
  Need(Apply(c,5,30)==WindowResult.TotalLimit,"sixth substitution refused");

  c=new SubstitutionWindowCore(Scope());Apply(c,1,10);Apply(c,2,20);Apply(c,3,30);
  int calls=0;
  Need(c.Execute(Scope(),4,40,WindowInterval.InPlay,1,delegate { calls++;return true; })==WindowResult.WindowLimit&&calls==0,"fourth window refused before native call");
  Need(Apply(c,4,40,2,WindowInterval.HalfTime)==WindowResult.Applied,"half-time free after three used windows");
  Need(c.Snapshot().UsedWindows==3&&c.Snapshot().UsedSubstitutions==5,"half-time preserves window count");

  c=new SubstitutionWindowCore(Scope());
  Need(c.Execute(Scope(),1,10,WindowInterval.InPlay,1,delegate { return false; })==WindowResult.NativeRejected,"rejected native change");
  Need(c.Snapshot().UsedWindows==0&&c.Snapshot().LastEventId==0,"rejection changes no counter");
  Need(Apply(c,1,10)==WindowResult.Applied,"retry after native rejection");
  Need(c.Execute(Scope(),1,10,WindowInterval.InPlay,1,delegate { calls++;return true; })==WindowResult.Replay&&calls==0,"duplicate event does not replay native change");
  Need(Apply(c,1,10,2)==WindowResult.InvalidEvent,"same event different payload refused");
  c.CloseSeries(Scope(),10);
  Need(Apply(c,2,10)==WindowResult.ClosedOrOldSeries,"closed window cannot reopen");
  Need(Apply(c,2,11)==WindowResult.Applied,"new pause starts new window");

  var snap=c.Snapshot();var restored=SubstitutionWindowCore.Restore(Scope(),snap);
  Need(restored.Snapshot().UsedWindows==2&&restored.Snapshot().UsedSubstitutions==2,"snapshot restores both counters");
  Need(restored.Execute(Scope(),2,11,WindowInterval.InPlay,1,delegate { calls++;return true; })==WindowResult.Replay,"restore keeps event deduplication");
  bool rejected=false;
  try { SubstitutionWindowCore.Restore(Scope(915),snap); }catch(ArgumentException) { rejected=true; }
  Need(rejected,"snapshot cannot switch teams");
  snap.UsedWindows=3;snap.UsedSubstitutions=2;rejected=false;
  try { SubstitutionWindowCore.Restore(Scope(),snap); }catch(ArgumentException) { rejected=true; }
  Need(rejected,"invalid snapshot refused");

  c=new SubstitutionWindowCore(Scope());
  Need(c.Execute(Scope(915),1,10,WindowInterval.InPlay,1,delegate { calls++;return true; })==WindowResult.ScopeMismatch,"other side isolated");
  Need(c.Execute(new WindowScope(2,100,1900000001,1139),1,10,WindowInterval.InPlay,1,delegate { return true; })==WindowResult.ScopeMismatch,"other world isolated");
  Need(c.Execute(new WindowScope(1,101,1900000001,1139),1,10,WindowInterval.InPlay,1,delegate { return true; })==WindowResult.ScopeMismatch,"new match isolated");
  Need(c.Execute(new WindowScope(1,100,45,1139),1,10,WindowInterval.InPlay,1,delegate { return true; })==WindowResult.ScopeMismatch,"other competition isolated");
  Need(c.Execute(Scope(),1,10,(WindowInterval)9,1,delegate { return true; })==WindowResult.InvalidEvent,"unobserved phase refused");
  try { c.Execute(Scope(),1,10,WindowInterval.InPlay,1,delegate { throw new Exception("native callback failed"); }); }catch(Exception) { }
  Need(c.Snapshot().UsedWindows==0&&c.Snapshot().UsedSubstitutions==0,"callback exception consumes no counters");

  c=new SubstitutionWindowCore(Scope());int nativeCalls=0;
  ThreadStart job=delegate { c.Execute(Scope(),1,10,WindowInterval.InPlay,1,delegate { Interlocked.Increment(ref nativeCalls);return true; }); };
  var threads=new Thread[12];for(int i=0;i<threads.Length;i++){threads[i]=new Thread(job);threads[i].Start();}
  foreach(var t in threads)t.Join();
  Need(nativeCalls==1&&c.Snapshot().UsedSubstitutions==1&&c.Snapshot().UsedWindows==1,"concurrent duplicate event commits once");
  Console.WriteLine("PASS_WINDOW_CORE_CHECKS="+checks+"; FM08_ADAPTER_NOT_IMPLEMENTED");
 }
}
