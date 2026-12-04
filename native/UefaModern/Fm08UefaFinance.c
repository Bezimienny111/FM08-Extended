#include "Fm08UefaFinance.h"
#include "Fm08UefaFinance2Native.h"
#include <stdlib.h>
#include <string.h>
#include <intrin.h>
#pragma intrinsic(_InterlockedCompareExchange)
#pragma intrinsic(_InterlockedExchange)
static void *volatile finance_lifecycle_owner;
int __cdecl fm08_uefa_finance_owner_claim(void *owner)
{
    void *previous;if(!owner)return 0;
    previous=_InterlockedCompareExchangePointer(&finance_lifecycle_owner,owner,0);
    return !previous||previous==owner;
}
int __cdecl fm08_uefa_finance_owner_release(void *owner)
{return owner&&_InterlockedCompareExchangePointer(&finance_lifecycle_owner,0,owner)==owner;}

static int allowed(int amount) { return amount > 0 && amount <= 1000000000; }
static volatile long finance_settlement_busy;

int __cdecl fm08_uefa_finance_valid(const fm08_uefa_finance_book *book, const int *uids, int count)
{
    int i, j;
    if (!book || !uids || count != 108 || book->abi != 1) return 0;
    for (i = 0; i < count; ++i) {
        const fm08_uefa_finance_receipt *r = &book->teams[i];
        if (uids[i] <= 0 || r->team_uid != uids[i] || r->paid > 3u) return 0;
        for (j = 0; j < i; ++j) if (uids[i] == uids[j]) return 0;
        if ((r->paid & UEFA_FINANCE_ENTRY) ? !allowed(r->entry_base) : r->entry_base != 0) return 0;
        if ((r->paid & UEFA_FINANCE_TV) ? !allowed(r->tv_base) : r->tv_base != 0) return 0;
    }
    return 1;
}

int __cdecl fm08_uefa_finance_init(fm08_uefa_finance_book *book, const int *uids, int count)
{
    fm08_uefa_finance_book candidate;
    int i;
    if (!book || !uids || count != 108) return 0;
    memset(&candidate, 0, sizeof candidate); candidate.abi = 1;
    for (i = 0; i < count; ++i) candidate.teams[i].team_uid = uids[i];
    if (!fm08_uefa_finance_valid(&candidate, uids, count)) return 0;
    *book = candidate; return 1;
}

int __cdecl fm08_uefa_finance_apply(fm08_uefa_finance_book *book, const int *uids,
    int count, int cup, int kind, const fm08_uefa_finance_quote *quotes,
    uefa_finance_credit credit, void *context, int *new_credits)
{
    int i, credited = 0;
    if (new_credits) *new_credits = 0;
    if (!new_credits || !quotes || !credit || cup < 0 || cup > 2
        || (kind != UEFA_FINANCE_ENTRY && kind != UEFA_FINANCE_TV)
        || !fm08_uefa_finance_valid(book, uids, count)) return 0;
    // Whole-field preflight, including previously paid amounts, before the
    // first native credit. A bad last quote cannot partially pay this field.
    for (i = 0; i < 36; ++i) {
        fm08_uefa_finance_receipt *r = &book->teams[cup * 36 + i];
        int old = kind == UEFA_FINANCE_ENTRY ? r->entry_base : r->tv_base;
        if (quotes[i].team_uid != r->team_uid || !allowed(quotes[i].amount_base)
            || ((r->paid & (unsigned int)kind) && old != quotes[i].amount_base)) return 0;
    }
    for (i = 0; i < 36; ++i) {
        fm08_uefa_finance_receipt *r = &book->teams[cup * 36 + i];
        if (r->paid & (unsigned int)kind) continue;
        if (!credit(context, r->team_uid, quotes[i].amount_base,
            kind == UEFA_FINANCE_ENTRY ? 3 : 8)) { *new_credits = credited; return 0; }
        if (kind == UEFA_FINANCE_ENTRY) r->entry_base = quotes[i].amount_base;
        else r->tv_base = quotes[i].amount_base;
        r->paid |= (unsigned int)kind; ++credited;
    }
    *new_credits = credited; return 1;
}

int __cdecl fm08_uefa_finance_tv_euro(int value)
{
    if (value < 0 || value > 20) return -1;
    return value >= 18 ? 25000000 : value >= 15 ? 16000000
        : value >= 11 ? 8000000 : value >= 6 ? 3000000 : 1000000;
}

int __cdecl fm08_uefa_finance_tv_base(int base, int origin, int association, int f4)
{
    double factor;
    if (!allowed(base) || origin < -1 || origin > 255 || association < -1
        || association > 255 || f4 < 0 || f4 > 255) return -1;
    // Match native converted-currency -> double multiplier -> truncation ->
    // integer halves order. Do not multiply EUR first and then convert.
    factor = origin == 5 ? 5.0 / 6.0 : origin == 6 ? 5.0 / 7.0 : origin == 3 ? 5.0 / 8.0 : 1.0;
    base = (int)((double)base * factor);
    if (association > 5) base /= 2;
    if (f4 != 1) base /= 2;
    return base;
}

int __cdecl fm08_uefa_finance_modern_tv_base(int base, int entry_round, int position, int f4)
{
    if (!allowed(base) || entry_round < 0 || entry_round > 4
        || position < 1 || position > 36 || f4 < 0 || f4 > 255) return -1;
    // Approved modern rational policy: convert first, then exact integer floor.
    // Q1=5/9 is not native origin7, and must never enter the legacy route.
    if (entry_round) base = (int)(((__int64)base * 5) / (10 - entry_round));
    if (position > 24) base /= 2;
    if (f4 != 1) base /= 2;
    return base;
}

int __cdecl fm08_uefa_finance_el_tv_euro(int value)
{
    if (value < 0 || value > 20) return -1;
    return value >= 18 ? 3500000 : value >= 15 ? 2000000
        : value >= 11 ? 1000000 : value >= 6 ? 500000 : 250000;
}

int __cdecl fm08_uefa_finance_el_tv_base(int tier, int semi, int final, int is_semi, int is_final)
{
    int supplement;
    if (!allowed(tier) || !allowed(semi) || !allowed(final)
        || (is_semi != 0 && is_semi != 1) || (is_final != 0 && is_final != 1)
        || (is_final && !is_semi)) return -1;
    supplement = is_final ? final : is_semi ? semi : 0;
    if (tier > 1000000000 - supplement) return -1;
    return tier + supplement;
}

static int slot_of(const int *uids, int cup, int uid)
{
    int i;
    for (i = cup * 36; i < cup * 36 + 36; ++i) if (uids[i] == uid) return i;
    return -1;
}

int __cdecl fm08_uefa_finance_native_book_valid(const fm08_uefa_finance_book *book,
    const int *uids, int count)
{
    int i, el_tv = 0;
    if (!fm08_uefa_finance_valid(book, uids, count)) return 0;
    for (i = 36; i < 72; ++i) if (book->teams[i].paid & UEFA_FINANCE_TV) ++el_tv;
    if (el_tv > 8) return 0;
    for (i = 72; i < 108; ++i) if (book->teams[i].paid) return 0;
    return 1;
}

int __cdecl fm08_uefa_finance_events(const fm08_uefa_finance_book *book,
    const int *uids, int count)
{
    int i, events = 0;
    if (!fm08_uefa_finance_native_book_valid(book, uids, count)) return -1;
    for (i = 0; i < 108; ++i) {
        if (book->teams[i].paid & UEFA_FINANCE_ENTRY) ++events;
        if (book->teams[i].paid & UEFA_FINANCE_TV) ++events;
    }
    return events;
}

int __cdecl fm08_uefa_finance_apply_field(fm08_uefa_finance_book *book,
    const int *uids, int count, int cup, int kind,
    const fm08_uefa_finance_quote *quotes, int quote_count,
    uefa_finance_credit credit, void *context, int *new_credits)
{
    int slots[36], i, j, credited = 0;
    if (new_credits) *new_credits = 0;
    if (!new_credits || !quotes || !credit || cup < 0 || cup > 1
        || (kind != UEFA_FINANCE_ENTRY && kind != UEFA_FINANCE_TV)
        || quote_count != ((cup == 1 && kind == UEFA_FINANCE_TV) ? 8 : 36)
        || !fm08_uefa_finance_native_book_valid(book, uids, count)) return 0;
    for (i = 0; i < quote_count; ++i) {
        const fm08_uefa_finance_receipt *receipt;
        int old;
        slots[i] = slot_of(uids, cup, quotes[i].team_uid);
        if (slots[i] < 0 || !allowed(quotes[i].amount_base)) return 0;
        for (j = 0; j < i; ++j) if (slots[j] == slots[i]) return 0;
        // Use an array scan rather than a36-bit mask in a32-bit integer.
        receipt = &book->teams[slots[i]];
        old = kind == UEFA_FINANCE_ENTRY ? receipt->entry_base : receipt->tv_base;
        if ((receipt->paid & (unsigned int)kind) && old != quotes[i].amount_base) return 0;
    }
    // A changed eight-club TV field must not silently retain a ninth credit
    // from a different prior proposal, including after partial retry/load.
    for (i = cup * 36; i < cup * 36 + 36; ++i) {
        if (!(book->teams[i].paid & (unsigned int)kind)) continue;
        for (j = 0; j < quote_count && slots[j] != i; ++j) {}
        if (j == quote_count) return 0;
    }
    for (i = 0; i < quote_count; ++i) {
        fm08_uefa_finance_receipt *receipt = &book->teams[slots[i]];
        if (receipt->paid & (unsigned int)kind) continue;
        if (!credit(context, receipt->team_uid, quotes[i].amount_base,
            kind == UEFA_FINANCE_ENTRY ? 3 : 8)) { *new_credits = credited; return 0; }
        if (kind == UEFA_FINANCE_ENTRY) receipt->entry_base = quotes[i].amount_base;
        else receipt->tv_base = quotes[i].amount_base;
        receipt->paid |= (unsigned int)kind; ++credited;
    }
    *new_credits = credited; return 1;
}

typedef unsigned char finance_byte;
typedef struct {
    const fm08_uefa_finance_api *api;
    void *comp, *stage;
    void *teams[36], *finances[36];
    fm08_uefa_finance_quote quotes[36];
    int quote_count, season, cup;
} finance_native_batch;

static int native_base(const fm08_uefa_finance_api *api, int cash, int currency)
{
    __int64 result = api->convert(cash, 0, currency, 0);
    if (result <= 0 || result > 1000000000) return -1;
    return (int)result;
}

static int native_finance_identity(const fm08_uefa_finance_api *api,const void *finance)
{
    const void *vtable;
    if(!api||!finance)return 0;
    vtable=*(const void *const *)finance;
    if(vtable==api->finance_vtable)return 1;
    // Pinned FM08 has two legitimate concrete layouts. D6F310 dispatches via
    // +9C/+A8: base C5E170 adds balance+4; full CC7C50/CC7CE0 adds the same
    // balance and detailed category totals. Other API bindings retain exact
    // identity; this does not admit arbitrary RTTI subtypes or null objects.
    return api->finance_vtable==(const void *)0x015994B4
        &&vtable==(const void *)0x0159865C;
}

static int member(const int *values, int count, int uid)
{
    int i;
    for (i = 0; i < count; ++i) if (values[i] == uid) return 1;
    return 0;
}

static int el_field_valid(const fm08_uefa_finance_el_field *el, const int *uids)
{
    int i, j;
    if (!el) return 0;
    for (i = 0; i < 8; ++i) {
        if (slot_of(uids, 1, el->quarter[i]) < 0) return 0;
        for (j = 0; j < i; ++j) if (el->quarter[i] == el->quarter[j]) return 0;
    }
    for (i = 0; i < 4; ++i) {
        if (!member(el->quarter, 8, el->semi[i])) return 0;
        for (j = 0; j < i; ++j) if (el->semi[i] == el->semi[j]) return 0;
    }
    return el->final[0] != el->final[1]
        && member(el->semi, 4, el->final[0]) && member(el->semi, 4, el->final[1]);
}

static int cl_inputs_valid(const fm08_uefa_finance_cl_inputs *cl, const int *uids, int season)
{
    int i;
    if (!cl || cl->abi != 1 || cl->season != season) return 0;
    for (i = 0; i < 36; ++i) {
        const fm08_uefa_finance_cl_fact *f = &cl->teams[i];
        if (f->team_uid != uids[i] || (f->known != 3u && f->known != 7u)
            || f->origin_type < -1 || f->origin_type > 255
            || f->parameter3 < -1 || f->parameter3 > 127
            || (!(f->known & UEFA_FINANCE_HISTORY_PRESENT) && f->parameter3 != -1)) return 0;
    }
    return 1;
}

int __cdecl fm08_uefa_finance_modern_cl_valid(
    const fm08_uefa_finance_modern_cl_inputs *cl, const int *uids, int count, int season)
{
    int i, j;
    if (!cl || !uids || count != 108 || season < 1900 || season > 2200
        || cl->magic != UEFA_FINANCE_MODERN_MAGIC || cl->abi != UEFA_FINANCE_MODERN_ABI
        || cl->byte_size != sizeof *cl || cl->policy != UEFA_FINANCE_MODERN_POLICY
        || cl->season != season || cl->team_count != 36) return 0;
    for (i = 0; i < 108; ++i) {
        if (uids[i] <= 0) return 0;
        for (j = 0; j < i; ++j) if (uids[j] == uids[i]) return 0;
    }
    for (i = 0; i < 36; ++i) {
        const fm08_uefa_finance_modern_cl_fact *f = &cl->teams[i];
        if (f->team_uid != uids[i] || f->known != 3u || f->entry_round < 0
            || f->entry_round > 4 || f->final_league_position < 1
            || f->final_league_position > 36) return 0;
        for (j = 0; j < i; ++j)
            if (cl->teams[j].final_league_position == f->final_league_position) return 0;
    }
    return 1;
}

static int prepare_native(finance_native_batch *batch, const fm08_uefa_finance_api *api,
    void *raw_comp, void *raw_stage, void *raw_final, int season, const int *uids, int count,
    int cup, int kind, const fm08_uefa_finance_el_field *el,
    const fm08_uefa_finance_cl_inputs *cl, const fm08_uefa_finance_modern_cl_inputs *modern,
    const fm08_uefa_finance_quote *frozen,int frozen_count)
{
    const finance_byte *comp = (const finance_byte *)raw_comp, *stage = (const finance_byte *)raw_stage;
    const finance_byte *finished = (const finance_byte *)raw_final;
    void *teams[36], *finances[36];
    int i, j, base = 0, semi = 0, final = 0;
    if (!batch || !api || api->abi != 1 || !api->database || !api->team || !api->club
        || (!frozen && !api->nation) || (!cl && !modern && !frozen && (!api->qualification || !api->stats_row || !api->parameter))
        || (!frozen && !api->convert) || !api->pay || !api->comp_vtable || !api->league_vtable
        || !api->cup_vtable || (!cl && !modern && !frozen && !api->stats_vtable) || !api->finance_vtable
        || !comp || !stage || !uids || count != 108 || cup < 0 || cup > 1
        || (kind != UEFA_FINANCE_ENTRY && kind != UEFA_FINANCE_TV)
        || season < 1900 || season > 2200
        || *(const void *const *)comp != api->comp_vtable
        || *(const int *)(comp + 0x14) != (cup ? 1301396 : 1301394)
        || *(const unsigned short *)(comp + 0xD8) != season
        || *(const void *const *)(stage + 0x30) != comp) return 0;
    if (cl && (cup != 0 || kind != UEFA_FINANCE_TV || !cl_inputs_valid(cl, uids, season))) return 0;
    if (modern && (cl || cup != 0 || kind != UEFA_FINANCE_TV
        || !fm08_uefa_finance_modern_cl_valid(modern, uids, count, season))) return 0;
    if (frozen && (cl || modern || frozen_count != ((cup == 1 && kind == UEFA_FINANCE_TV) ? 8 : 36))) return 0;
    if (kind == UEFA_FINANCE_TV) {
        if (!finished || *(const void *const *)finished != api->cup_vtable
            || *(const void *const *)(finished + 0x30) != comp
            || finished[0x18] != 5 || finished[0x20] != 1) return 0;
    } else if (finished) return 0;
    if (cup == 1 && kind == UEFA_FINANCE_TV) {
        if (*(const void *const *)stage != api->cup_vtable || stage[0x18] != 5
            || stage != finished || stage[0x20] != 1 || !el_field_valid(el, uids)) return 0;
    } else if (*(const void *const *)stage != api->league_vtable || stage[0x18] != 0
        || stage[0x38] != 36 || (kind == UEFA_FINANCE_TV && stage[0x20] != 1)) return 0;
    for (i = 0; i < 108; ++i) {
        if (uids[i] <= 0) return 0;
        for (j = 0; j < i; ++j) if (uids[i] == uids[j]) return 0;
    }
    // Full36, including EL entrants who did not reach the quarterfinals.
    for (i = 0; i < 36; ++i) {
        const finance_byte *club;
        teams[i] = api->team(api->database, 0, uids[cup * 36 + i]);
        if (!teams[i] || *(const int *)((const finance_byte *)teams[i] + 0x14) != uids[cup * 36 + i]
            || ((const finance_byte *)teams[i])[0x40] != 0) return 0;
        club = (const finance_byte *)api->club(teams[i], 0);
        if (!club) return 0;
        finances[i] = *(void *const *)(club + 0x11C);
        if (!native_finance_identity(api,finances[i])) return 0;
    }
    if (!frozen && kind == UEFA_FINANCE_ENTRY) {
        // CL actual native E1E280, not unsupported XML apmn5.4m.
        // EL actual E1ED00 uses CHF22, not EUR7.
        base = native_base(api, cup ? 1000000 : 4400000, cup ? 22 : 7);
        if (!allowed(base)) return 0;
    } else if (!frozen && cup == 1) {
        semi = native_base(api, 797000, 7);
        final = native_base(api, 1112500, 7);
        if (!allowed(semi) || !allowed(final)) return 0;
    }
    memset(batch, 0, sizeof *batch);
    batch->api = api; batch->comp = raw_comp; batch->stage = raw_stage;
    batch->season = season; batch->cup = cup;
    batch->quote_count = (cup == 1 && kind == UEFA_FINANCE_TV) ? 8 : 36;
    for (i = 0; i < batch->quote_count; ++i) {
        int index = i, uid, amount = base;
        if (batch->quote_count == 8) index = slot_of(uids, 1, el->quarter[i]) - 36;
        uid = uids[cup * 36 + index];
        if (frozen) {
            if (frozen[i].team_uid != uid || !allowed(frozen[i].amount_base)) return 0;
            amount = frozen[i].amount_base;
        } else if (kind == UEFA_FINANCE_TV) {
            const finance_byte *nation = (const finance_byte *)api->nation(teams[index], 0);
            int euro;
            if (!nation) return 0;
            euro = cup ? fm08_uefa_finance_el_tv_euro((signed char)nation[0xF7])
                : fm08_uefa_finance_tv_euro((signed char)nation[0xF7]);
            if (euro <= 0) return 0;
            amount = native_base(api, euro, 7);
            if (!allowed(amount)) return 0;
            if (cup) amount = fm08_uefa_finance_el_tv_base(amount, semi, final,
                member(el->semi, 4, uid), member(el->final, 2, uid));
            else if (modern) {
                amount = fm08_uefa_finance_modern_tv_base(amount, modern->teams[index].entry_round,
                    modern->teams[index].final_league_position, nation[0xF4]);
            } else {
                int type, parameter;
                if (cl) { type = cl->teams[index].origin_type; parameter = cl->teams[index].parameter3; }
                else {
                    const finance_byte *origin = (const finance_byte *)api->qualification(raw_comp, 0, teams[index]);
                    void *stats = *(void *const *)(comp + 0xE0), *row;
                    if (!stats || *(const void *const *)stats != api->stats_vtable
                        || *(const void *const *)((const finance_byte *)stats + 8) != comp) return 0;
                    row = api->stats_row(stats, 0, teams[index]);
                    type = origin ? origin[4] : -1;
                    parameter = row ? api->parameter(row, 0, 3) : -1;
                }
                amount = fm08_uefa_finance_tv_base(amount, type, parameter, nation[0xF4]);
            }
            if (!allowed(amount)) return 0;
        }
        batch->teams[i] = teams[index]; batch->finances[i] = finances[index];
        batch->quotes[i].team_uid = uid; batch->quotes[i].amount_base = amount;
    }
    return 1;
}

int __cdecl fm08_uefa_finance_quote_frozen(const fm08_uefa_finance_api *api,
    void *comp, void *stage, void *final_stage, int season, const int *uids, int count, int cup,
    int kind, const fm08_uefa_finance_el_field *el, const fm08_uefa_finance_cl_inputs *cl,
    fm08_uefa_finance_quote *quotes, int capacity, int *quote_count)
{
    finance_native_batch batch;
    if (quote_count) *quote_count = 0;
    if (!quote_count || !quotes || !prepare_native(&batch, api, comp, stage, final_stage, season,
        uids, count, cup, kind, el, cl, 0, 0, 0) || capacity < batch.quote_count) return 0;
    memcpy(quotes, batch.quotes, (size_t)batch.quote_count * sizeof *quotes);
    *quote_count = batch.quote_count; return 1;
}

int __cdecl fm08_uefa_finance_quote_modern_cl_tv(const fm08_uefa_finance_api *api,
    void *comp, void *stage, void *final_stage, int season, const int *uids, int count,
    const fm08_uefa_finance_modern_cl_inputs *cl,
    fm08_uefa_finance_quote *quotes, int capacity, int *quote_count)
{
    finance_native_batch batch;
    if (quote_count) *quote_count = 0;
    if (!cl || !quote_count || !quotes || !prepare_native(&batch, api, comp, stage,
        final_stage, season, uids, count, 0, UEFA_FINANCE_TV, 0, 0, cl, 0, 0)
        || capacity < batch.quote_count) return 0;
    memcpy(quotes, batch.quotes, (size_t)batch.quote_count * sizeof *quotes);
    *quote_count = batch.quote_count; return 1;
}

int __cdecl fm08_uefa_finance_quote_native(const fm08_uefa_finance_api *api,
    void *comp, void *stage, void *final_stage, int season, const int *uids, int count, int cup,
    int kind, const fm08_uefa_finance_el_field *el,
    fm08_uefa_finance_quote *quotes, int capacity, int *quote_count)
{
    return fm08_uefa_finance_quote_frozen(api, comp, stage, final_stage, season,
        uids, count, cup, kind, el, 0, quotes, capacity, quote_count);
}

static int __cdecl native_credit(void *context, int uid, int amount, int income)
{
    finance_native_batch *batch = (finance_native_batch *)context;
    const finance_byte *comp = (const finance_byte *)batch->comp;
    int i;
    if (*(const void *const *)comp != batch->api->comp_vtable
        || *(const int *)(comp + 0x14) != (batch->cup ? 1301396 : 1301394)
        || *(const unsigned short *)(comp + 0xD8) != batch->season
        || *(const void *const *)((const finance_byte *)batch->stage + 0x30) != comp) return 0;
    for (i = 0; i < batch->quote_count; ++i) if (batch->quotes[i].team_uid == uid) {
        const finance_byte *club = (const finance_byte *)batch->api->club(batch->teams[i], 0);
        if (!club || *(void *const *)(club + 0x11C) != batch->finances[i]
            || !native_finance_identity(batch->api,batch->finances[i])
            || batch->quotes[i].amount_base != amount || (income != 3 && income != 8)) return 0;
        batch->api->pay(batch->comp, 0, batch->teams[i], amount, income, batch->stage);
        return 1; // only after native D6F310 actually returned
    }
    return 0;
}

static int settle_inputs(fm08_uefa_finance_book *book,
    const fm08_uefa_finance_api *api, void *comp, void *stage, void *final_stage, int season,
    const int *uids, int count, int cup, int kind,
    const fm08_uefa_finance_el_field *el, const fm08_uefa_finance_cl_inputs *cl,
    const fm08_uefa_finance_modern_cl_inputs *modern, int *new_credits)
{
    finance_native_batch batch;
    int result = 0;
    if (new_credits) *new_credits = 0;
    if (!new_credits || _InterlockedCompareExchange(&finance_settlement_busy, 1, 0)) return 0;
    if (fm08_uefa_finance_native_book_valid(book, uids, count)
        && prepare_native(&batch, api, comp, stage, final_stage, season, uids, count, cup, kind, el, cl, modern, 0, 0))
        result = fm08_uefa_finance_apply_field(book, uids, count, cup, kind,
            batch.quotes, batch.quote_count, native_credit, &batch, new_credits);
    _InterlockedExchange(&finance_settlement_busy, 0);
    return result;
}

int __cdecl fm08_uefa_finance_apply_frozen_native(fm08_uefa_finance_book *book,
    const fm08_uefa_finance_api *api,void *comp,void *stage,void *final_stage,int season,
    const int *uids,int count,int cup,int kind,const fm08_uefa_finance_el_field *el,
    const fm08_uefa_finance_quote *quotes,int quote_count,int *new_credits)
{
    finance_native_batch batch;
    int result=0;
    if(new_credits)*new_credits=0;
    if(!new_credits||!quotes||_InterlockedCompareExchange(&finance_settlement_busy,1,0))return 0;
    if(fm08_uefa_finance_native_book_valid(book,uids,count)
        &&prepare_native(&batch,api,comp,stage,final_stage,season,uids,count,cup,kind,el,0,0,quotes,quote_count))
        result=fm08_uefa_finance_apply_field(book,uids,count,cup,kind,batch.quotes,
            batch.quote_count,native_credit,&batch,new_credits);
    _InterlockedExchange(&finance_settlement_busy,0);return result;
}

int __cdecl fm08_uefa_finance_settle_frozen(fm08_uefa_finance_book *book,
    const fm08_uefa_finance_api *api, void *comp, void *stage, void *final_stage, int season,
    const int *uids, int count, int cup, int kind,
    const fm08_uefa_finance_el_field *el, const fm08_uefa_finance_cl_inputs *cl, int *new_credits)
{
    return settle_inputs(book, api, comp, stage, final_stage, season, uids, count,
        cup, kind, el, cl, 0, new_credits);
}

int __cdecl fm08_uefa_finance_settle_modern_cl_tv(fm08_uefa_finance_book *book,
    const fm08_uefa_finance_api *api, void *comp, void *stage, void *final_stage,
    int season, const int *uids, int count,
    const fm08_uefa_finance_modern_cl_inputs *cl, int *new_credits)
{
    if (!cl) { if (new_credits) *new_credits = 0; return 0; }
    return settle_inputs(book, api, comp, stage, final_stage, season, uids, count,
        0, UEFA_FINANCE_TV, 0, 0, cl, new_credits);
}

int __cdecl fm08_uefa_finance_settle_native(fm08_uefa_finance_book *book,
    const fm08_uefa_finance_api *api, void *comp, void *stage, void *final_stage, int season,
    const int *uids, int count, int cup, int kind,
    const fm08_uefa_finance_el_field *el, int *new_credits)
{
    return fm08_uefa_finance_settle_frozen(book, api, comp, stage, final_stage, season,
        uids, count, cup, kind, el, 0, new_credits);
}

int __cdecl fm08_uefa_finance_preflight_frozen_native(const fm08_uefa_finance_api *api,
    void *comp,void *stage,void *final_stage,int season,const int *uids,int count,
    int cup,int kind,const fm08_uefa_finance_el_field *el,
    const fm08_uefa_finance_quote *quotes,int quote_count)
{
    finance_native_batch batch;int result;
    if(!quotes||_InterlockedCompareExchange(&finance_settlement_busy,1,0))return 0;
    result=prepare_native(&batch,api,comp,stage,final_stage,season,uids,count,cup,kind,el,0,0,quotes,quote_count);
    _InterlockedExchange(&finance_settlement_busy,0);return result;
}

// Separate policy2 payment contexts. The classic quote/subset/rate guards above
// are deliberately unchanged. Eligibility and approved prices belong to the
// sporting/financial owner, never to this raw native identity/FX layer.
struct fm08_uefa_awards2_native_batch {
    unsigned int magic;fm08_uefa_finance_api api;
    uefa_awards2_resolve_comp resolve;void *context;int season,kind,cup,count,for_payment;
    fm08_uefa_award2 rows[512];void *comps[512],*stages[512],*teams[512],*finances[512];
};
static int awards2_context(fm08_uefa_awards2_native_batch *b,int at,int first)
{
    const fm08_uefa_award2 *r=&b->rows[at];const finance_byte *comp,*stage,*club,*team;
    const void *const *stages;void *finance;
    comp=b->resolve(b->context,r->competition_uid);
    if(!comp||*(const void *const *)comp!=b->api.comp_vtable
        ||*(const int *)(comp+0x14)!=r->competition_uid||*(const unsigned short *)(comp+0xD8)!=b->season
        ||comp[0xE9]!=(r->competition_uid==1301394?21:22)
        ||r->stage_index<0||r->stage_index>=comp[0xD4])return 0;
    stages=*(const void *const *const *)(comp+0xD0);
    if(!stages||!(stage=stages[r->stage_index])||stage[0x18]!=r->stage_index
        ||*(const void *const *)(stage+0x30)!=comp)return 0;
    if(r->stage_index==0){
        if(*(const void *const *)stage!=b->api.league_vtable||stage[0x38]!=36)return 0;
        if(b->for_payment&&r->kind==3&&stage[0x20]!=1)return 0;
    }else if(*(const void *const *)stage!=b->api.cup_vtable||stage[0x20]!=1)return 0;
    if(b->for_payment&&r->kind==2){const finance_byte *final;
        if(comp[0xD4]<=5||!(final=stages[5])||*(const void *const *)final!=b->api.cup_vtable
            ||final[0x18]!=5||final[0x20]!=1||*(const void *const *)(final+0x30)!=comp||stage[0x20]!=1)return 0;
    }
    team=b->api.team(b->api.database,0,r->team_uid);
    if(!team||*(const int *)(team+0x14)!=r->team_uid||team[0x40]!=0)return 0;
    club=b->api.club((void *)team,0);if(!club)return 0;
    finance=*(void *const *)(club+0x11C);if(!native_finance_identity(&b->api,finance))return 0;
    if(first){b->comps[at]=(void *)comp;b->stages[at]=(void *)stage;b->teams[at]=(void *)team;b->finances[at]=finance;}
    else if(b->comps[at]!=comp||b->stages[at]!=stage||b->teams[at]!=team||b->finances[at]!=finance)return 0;
    return 1;
}
static fm08_uefa_awards2_native_batch *awards2_prepare(const fm08_uefa_finance_api *api,
    uefa_awards2_resolve_comp resolve,void *context,int season,int kind,int cup,
    const fm08_uefa_award2 *quotes,int count,int for_payment)
{
    fm08_uefa_awards2_native_batch *b;int i,j;
    if(!api||api->abi!=1||!api->database||!api->team||!api->club||!api->pay
        ||(!for_payment&&!api->convert)||!api->comp_vtable||!api->league_vtable||!api->cup_vtable
        ||!api->finance_vtable||!resolve||!quotes||season<1900||season>2200||kind<1||kind>4
        ||(kind==4?(cup!=-1||count<108||count>512):(cup<0||cup>2||count!=36)))return 0;
    b=calloc(1,sizeof *b);if(!b)return 0;
    b->api=*api;b->resolve=resolve;b->context=context;b->season=season;b->kind=kind;b->cup=cup;b->count=count;b->for_payment=for_payment;
    for(i=0;i<count;++i){const fm08_uefa_award2 *r=&quotes[i];int c;
        c=r->competition_uid==1301394?0:r->competition_uid==1301396?1:r->competition_uid==99000001?2:-1;
        if(r->team_uid<=0||r->kind!=kind||r->paid<0||r->paid>1||c<0||(kind!=4&&c!=cup))goto fail;
        if(kind==4){
            if(i&&quotes[i-1].team_uid>=r->team_uid)goto fail;
            if(r->stage_index!=0&&(r->stage_index<6||r->stage_index>(c==1?10:12)))goto fail;
            if(r->reason==1&&r->stage_index==0)goto fail; // no fee for a never-played direct entry
        }else if(r->stage_index!=0)goto fail;
        for(j=0;j<i;++j)if(quotes[j].team_uid==r->team_uid)goto fail;
        if(r->reason==2){if(kind!=4||r->amount_eur||r->amount_base||r->paid)goto fail;}
        else if(r->reason!=1||!allowed(r->amount_eur)
            ||(for_payment?!allowed(r->amount_base):(r->amount_base||r->paid)))goto fail;
        b->rows[i]=*r;b->rows[i].paid=0;
        if(!awards2_context(b,i,1))goto fail;
    }
    if(!for_payment)for(i=0;i<count;++i)if(b->rows[i].reason==1){
        b->rows[i].amount_base=native_base(&b->api,b->rows[i].amount_eur,7);
        if(!allowed(b->rows[i].amount_base))goto fail;
    }
    // Conversion callbacks must not invalidate the preflighted field.
    for(i=0;i<count;++i)if(!awards2_context(b,i,0))goto fail;
    b->magic=0x32415744u;return b;
fail:free(b);return 0;
}
int __cdecl fm08_uefa_awards2_quote_native(const fm08_uefa_finance_api *api,
    uefa_awards2_resolve_comp resolve,void *context,int season,int kind,int cup,
    const fm08_uefa_award2 *quotes,int count,fm08_uefa_award2 *output,int capacity)
{
    fm08_uefa_awards2_native_batch *b;int result=0;
    if(!output||count<1||capacity<count||_InterlockedCompareExchange(&finance_settlement_busy,1,0))return 0;
    b=awards2_prepare(api,resolve,context,season,kind,cup,quotes,count,0);
    if(b){memcpy(output,b->rows,(size_t)count*sizeof *output);result=1;free(b);}
    _InterlockedExchange(&finance_settlement_busy,0);return result;
}
int __cdecl fm08_uefa_awards2_prepare_native(const fm08_uefa_finance_api *api,
    uefa_awards2_resolve_comp resolve,void *context,int season,int kind,int cup,
    const fm08_uefa_award2 *quotes,int count,fm08_uefa_awards2_native_batch **output)
{
    fm08_uefa_awards2_native_batch *b;
    if(!output||*output||_InterlockedCompareExchange(&finance_settlement_busy,1,0))return 0;
    b=awards2_prepare(api,resolve,context,season,kind,cup,quotes,count,1);if(b)*output=b;
    _InterlockedExchange(&finance_settlement_busy,0);return b!=0;
}
int __cdecl fm08_uefa_awards2_credit_native(void *context,const fm08_uefa_award2 *row,int income)
{
    fm08_uefa_awards2_native_batch *b=context;int i,result=0;
    if(!b||b->magic!=0x32415744u||!b->for_payment||!row||row->reason!=1||row->paid
        ||income!=(row->kind==2?8:3)||_InterlockedCompareExchange(&finance_settlement_busy,1,0))return 0;
    for(i=0;i<b->count;++i)if(b->rows[i].team_uid==row->team_uid){
        if(memcmp(&b->rows[i],row,sizeof *row)||!awards2_context(b,i,0))break;
        b->api.pay(b->comps[i],0,b->teams[i],row->amount_base,income,b->stages[i]);
        result=1;break; // only AFTER the trusted pinned native primitive returned
    }
    _InterlockedExchange(&finance_settlement_busy,0);return result;
}
int __cdecl fm08_uefa_awards2_release_native(fm08_uefa_awards2_native_batch *b)
{
    if(!b||b->magic!=0x32415744u||_InterlockedCompareExchange(&finance_settlement_busy,1,0))return 0;
    b->magic=0;free(b);_InterlockedExchange(&finance_settlement_busy,0);return 1;
}
