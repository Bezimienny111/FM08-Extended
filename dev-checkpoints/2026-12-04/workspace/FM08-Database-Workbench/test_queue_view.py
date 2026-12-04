import json
import time
import tkinter as tk
import unittest
import test_uid_queue as fixtures
from queue_view import QueueView


class QueueGuiTests(unittest.TestCase):
    def test_async_search_save_and_reopen(self):
        source,queue,folder=fixtures.QueueTests().fixture()
        try:root=tk.Tk()
        except tk.TclError as error:self.skipTest(str(error))
        root.withdraw()
        view=QueueView(root,queue,decision_actor='TEST_GUI_FIXTURE_NOT_USER_APPROVAL')
        def finish():
            deadline=time.monotonic()+5
            while view.job is not None and time.monotonic()<deadline:
                root.update();time.sleep(0.01)
            self.assertIsNone(view.job)
        view.query.set('lukasz zolc');view.search();finish()
        self.assertEqual(view.players.get_children(),('123',))
        view.actions.selection_set(view.actions.get_children()[0]);view.selected_action()
        view.uid.set('123');view.assign();finish()
        new_path=view.path
        self.assertNotEqual(new_path,queue)
        self.assertEqual(view.queue['actions'][0]['fm_uid'],123)
        self.assertEqual(view.queue['actions'][0]['operation_status'],'NOT_APPROVED')
        view.close()
        root=tk.Tk();root.withdraw()
        view=QueueView(root,new_path,decision_actor='TEST_GUI_FIXTURE_NOT_USER_APPROVAL')
        root.update_idletasks()
        self.assertEqual(view.actions.item(view.actions.get_children()[0])['values'][3],123)
        view.close()


if __name__=='__main__':unittest.main()
