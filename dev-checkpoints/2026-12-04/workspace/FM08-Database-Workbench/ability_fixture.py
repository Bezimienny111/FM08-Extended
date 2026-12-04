"""Explicit existing-PLAYER CA/PA delta; no wage, attribute or identity creation."""
from datetime import date


def validate(action):
    required={'action_id','uid','expected_ca','expected_pa','ca','pa','effective_date_fm'}
    if set(action)!=required or not isinstance(action['action_id'],str) or not action['action_id'].strip():
        raise ValueError('Explicit ability action schema required')
    if type(action['uid']) is not int or not 0<action['uid']<2147483647:raise ValueError('Explicit PLAYER UID required')
    for ca,pa in [(action['expected_ca'],action['expected_pa']),(action['ca'],action['pa'])]:
        if type(ca) is not int or type(pa) is not int or not 0<=ca<=200 or not -10<=pa<=200:
            raise ValueError('CA0..200 and PA-10..200,positive PA>=CA required')
    if action['pa']>0 and action['pa']<action['ca']:raise ValueError('New positive PA must be at least CA')
    if not 1900<=date.fromisoformat(action['effective_date_fm']).year<=2100:raise ValueError('Explicit FM snapshot date required')


def preflight(preview,action):
    validate(action)
    player=preview['player']
    if (int(player['UID']),int(player['CA']),int(player['PA']))!=(action['uid'],action['expected_ca'],action['expected_pa']):
        raise ValueError('Ability PLAYER identity or expected CA/PA changed')
    # Only typed PLAYER ability words change; employment/loan/retirement remain untouched.
