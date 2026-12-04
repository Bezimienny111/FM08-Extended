"""Reviewable GBP TV entitlement proposal, never credits native game money."""
import argparse
import csv
import json
from pathlib import Path
import ext_profile
import workbench as wb


def allocate(pool, weights):
    if type(pool) is not int or pool < 0 or not weights or any(type(w) is not int or w <= 0 for w in weights):
        raise ValueError('Integer GBP pool and positive integer weights required')
    total = sum(weights)
    quotes = [pool*w//total for w in weights]
    residual = pool-sum(quotes)
    order = sorted(range(len(weights)), key=lambda i:(-(pool*weights[i]%total),i))
    for i in order[:residual]: quotes[i] += 1
    if sum(quotes) != pool: raise ValueError('Pool not conserved')
    return quotes


def propose(facts):
    if facts.get('schema') != 1 or facts.get('currency') != 'GBP' or facts.get('clubs') != 20:
        raise ValueError('Reviewed20club GBP source required')
    keys = ['uk_equal_pool_gbp','uk_facility_pool_gbp','uk_merit_pool_gbp',
            'international_equal_pool_gbp','international_merit_pool_gbp','commercial_pool_gbp']
    if any(type(facts[k]) is not int or facts[k] < 0 for k in keys):
        raise ValueError('Whole nominal GBP source amounts required')
    if sum(facts[k] for k in keys) != facts['total_central_pool_gbp']:
        raise ValueError('Source central-payment components do not reconcile')
    equal_pool = facts['uk_equal_pool_gbp']+facts['international_equal_pool_gbp']
    merit_pool = facts['uk_merit_pool_gbp']+facts['international_merit_pool_gbp']
    equal = allocate(equal_pool, [1]*20)
    facility = allocate(facts['uk_facility_pool_gbp'], [1]*20)
    merit = allocate(merit_pool, list(range(20,0,-1)))
    rows = [dict(position=i+1,equal_tv_gbp=equal[i],facility_pool_equal_share_gbp=facility[i],
                 final_position_tv_gbp=merit[i],annual_tv_gbp=equal[i]+facility[i]+merit[i],
                 win_draw_bonus_gbp=0) for i in range(20)]
    pool = facts['total_central_pool_gbp']-facts['commercial_pool_gbp']
    if sum(r['annual_tv_gbp'] for r in rows) != pool:
        raise ValueError('Total TV pool not conserved')
    return dict(schema=1,status='PROPOSED_PROJECT_TV_ALLOCATION_NOT_APPROVED_OR_APPLIED',
                source_season=facts['season'],currency='GBP',clubs=20,total_tv_pool_gbp=pool,
                central_commercial_excluded_gbp=facts['commercial_pool_gbp'],
                per_match_win_draw_bonus_gbp=0,rows=rows,
                equal_component='Actual published UK/international equal-share pools divided equally',
                facility_component='PROJECT_APPROXIMATION: actual published facility pool divided equally; no invented UK match-selection figures',
                merit_component='Actual published UK/international merit pools distributed20..1 by final position',
                source_precision_gbp=facts['published_precision_gbp'],
                no_fabricated_exact_contract_values=True,no_native_currency_conversion=True,
                payment_schedule='PENDING',source_method='Model uses rounded published pool totals',
                future_multiple_league_pools='UNDECIDED_NOT_AUTOMATICALLY_MULTIPLIED',
                runtime_ready=False,game_accessed=False,native_credits=0)


def prepare(facts_path, output):
    facts_path,output=Path(facts_path).resolve(),Path(output).resolve()
    if (wb.HERE/'runs').resolve() not in output.parents or output.exists():
        raise ValueError('New proposal under Workbench/runs required')
    facts=ext_profile.read_json(facts_path)
    if wb.digest(wb.HERE/facts['retained_source_image']) != facts['source_image_sha256']:
        raise ValueError('Retained official source image differs')
    result=propose(facts)
    result.update(source_facts_sha256=wb.digest(facts_path),builder_sha256=wb.digest(Path(__file__)),
                  source_article=facts['source_article'],source_image=facts['source_image'])
    output.mkdir(parents=True,exist_ok=False)
    with (output/'annual-tv-by-position.csv').open('x',encoding='utf-8-sig',newline='') as stream:
        writer=csv.DictWriter(stream,fieldnames=list(result['rows'][0]));writer.writeheader();writer.writerows(result['rows'])
    wb.dump_new(output/'PROPOSAL.json',result)
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--facts',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();r=prepare(a.facts,a.output)
    print(json.dumps(dict(status=r['status'],tv_pool_gbp=r['total_tv_pool_gbp'],first=r['rows'][0]['annual_tv_gbp'],last=r['rows'][-1]['annual_tv_gbp'],native_credits=0)))
