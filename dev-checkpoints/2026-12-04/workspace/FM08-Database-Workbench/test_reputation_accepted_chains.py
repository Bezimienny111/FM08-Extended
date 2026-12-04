import unittest
from reputation_accepted_chains import chains

class AcceptedChainTests(unittest.TestCase):
    def test_interleaved_receivers(self):
        def e(seq,ptr,uid,old,new):
            return dict(sequence=seq,team_pointer=ptr,typed_team_uid=uid,old_reputation=old,requested_word=new,team_kind=0)
        rows=chains([e(1,100,1,4000,3998),e(2,200,2,4500,4501),e(3,100,1,3998,4002)])
        self.assertEqual([(r['Uid'],r['Attempts'],r['LastRequested']) for r in rows],[(1,2,4002),(2,1,4501)])
        self.assertEqual(chains([]),[])

    def test_gap_and_reordered_attempts_refuse(self):
        first=dict(sequence=1,team_pointer=100,typed_team_uid=1,old_reputation=4000,requested_word=3998,team_kind=0)
        next_event=dict(first,sequence=2,old_reputation=3999,requested_word=4000)
        with self.assertRaisesRegex(ValueError,'discontinuity'):chains([first,next_event])
        with self.assertRaisesRegex(ValueError,'discontinuity'):chains([first,dict(first,sequence=1,old_reputation=3998)])

if __name__=='__main__':unittest.main()
