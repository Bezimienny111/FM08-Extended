#include "Fm08UefaHost.h"
#include <stddef.h>
#include <string.h>
#include <stdlib.h>

typedef unsigned char byte;
typedef struct {
    void **vtable;
    void **data;
    signed char count;
    unsigned char capacity;
} comp_group;

typedef char require_x86_pointer_size[sizeof(void *) == 4 ? 1 : -1];
typedef char group_count_offset[offsetof(comp_group, count) == 8 ? 1 : -1];

static int uid_of(const void *object) { return *(const int *)((const byte *)object + 0x14); }

typedef struct {const void *vtable;void **data;short count,pad,capacity,pad2;} stats_team_array;
static int stats_members(void *comp,void **teams,int *count)
{
    const byte *stats=*(const byte *const *)((const byte *)comp+0xE0);const stats_team_array *rows;int i,j;
    *count=0;if(!stats)return 1;
    if(*(const unsigned int *)stats!=0x015F040Cu||*(const void *const *)(stats+8)!=comp)return 0;
    rows=(const stats_team_array *)(stats+0x2C);
    if((unsigned int)rows->vtable!=0x015F0310u||rows->count<0||rows->count>4096
        ||rows->capacity<rows->count||(rows->count&&!rows->data))return 0;
    for(i=0;i<rows->count;++i){const byte *row=rows->data[i];
        if(!row||!(teams[i]=*(void *const *)row))return 0;
        for(j=0;j<i;++j)if(teams[i]==teams[j])return 0;}
    *count=rows->count;return 1;
}
int __cdecl fm08_uefa_register_entrant_stats(void *comp,void *raw,void *database,
    uefa_team_lookup lookup,uefa_register_stats register_stats)
{
    const stats_team_array *field=raw;stats_team_array missing;
    void *needed[128],**before=NULL,**after=NULL;int uid,i,j,n=0,old_count=0,new_count=0,result=0;
    if(!comp||!field||!database||!lookup||!register_stats
        ||*(const unsigned int *)comp!=0x015F6D4Cu)return 0;
    uid=uid_of(comp);
    if((uid!=1301394&&uid!=1301396&&uid!=99000001)
        ||((const byte *)comp)[0xE9]!=(uid==1301394?21:22)
        ||(unsigned int)field->vtable!=0x012A9858u||!field->data
        ||field->count<2||field->count>128||field->capacity<field->count)return 0;
    before=malloc(4096*sizeof *before);after=malloc(4096*sizeof *after);if(!before||!after)goto done;
    if(!stats_members(comp,before,&old_count))goto done;
    for(i=0;i<field->count;++i){void *team=field->data[i];
        if(!team||uid_of(team)<=0||lookup(database,NULL,uid_of(team))!=team)goto done;
        for(j=0;j<i;++j)if(field->data[j]==team)goto done;
        for(j=0;j<old_count&&before[j]!=team;++j){}
        if(j==old_count)needed[n++]=team;
    }
    if(!n){result=2;goto done;}
    if(old_count+n>4096)goto done;
    // Borrowed stack TEAM_STEP_ARRAY, exactly as the native setup functions.
    // No native allocation ownership is transferred and no destructor is run.
    memset(&missing,0,sizeof missing);missing.vtable=field->vtable;missing.data=needed;
    missing.count=missing.capacity=(short)n;
    register_stats(comp,NULL,&missing,-1,-1,-1);
    if(!stats_members(comp,after,&new_count)||new_count!=old_count+n)goto done;
    for(i=0;i<old_count;++i){for(j=0;j<new_count&&after[j]!=before[i];++j){}if(j==new_count)goto done;}
    for(i=0;i<field->count;++i){for(j=0;j<new_count&&after[j]!=field->data[i];++j){}if(j==new_count)goto done;}
    result=1;
done:free(before);free(after);return result;
}
static int group_find(const comp_group *group, int uid)
{
    int i, found = -1;
    for (i = 0; i < group->count; ++i) {
        if (!group->data[i]) return -2;
        if (uid_of(group->data[i]) != uid) continue;
        if (found >= 0) return -2;
        found = i;
    }
    return found;
}
static void destroy(void *object)
{
    void **vt = *(void ***)object;
    ((uefa_object_destroy)vt[0])(object, NULL, 1);
}
static int finish(fm08_uefa_factory_result *out, int status)
{
    out->status = status;
    return status;
}

int __cdecl fm08_uefa_upgrade_group(void *raw_group, const fm08_uefa_factory_api *api,
    fm08_uefa_factory_result *out)
{
    static const int uids[4] = {1301394, 1301396, 1301398, 99000001};
    static const int kinds[4] = {21, 22, 4, 22};
    comp_group *g = (comp_group *)raw_group;
    void *old[16], *made[4] = {0}, *memory;
    int at[4], n, i, j, status;
    if (!out) return UEFA_FACTORY_BAD_INPUT;
    memset(out, 0, sizeof *out);
    if (!g || !api || api->abi != 1 || !api->allocate || !api->release_unconstructed
        || !api->construct || !api->base_vtable || !api->base_vtable[0])
        return finish(out, UEFA_FACTORY_BAD_INPUT);
    n = g->count; out->before_count = out->after_count = n;
    if (n < 4 || n > 15 || !g->data || !g->vtable || !g->vtable[0])
        return finish(out, UEFA_FACTORY_BAD_GROUP);
    for (i = 0; i < 4; ++i) at[i] = group_find(g, uids[i]);
    if (at[0] < 0 || at[1] < 0 || at[2] < 0 || group_find(g, 1301397) < 0 || at[3] == -2)
        return finish(out, UEFA_FACTORY_BAD_GROUP);
    if (at[3] >= 0) {
        for (i = 0; i < 4; ++i) {
            if (*(void ***)g->data[at[i]] != api->base_vtable) return finish(out, UEFA_FACTORY_BAD_GROUP);
            out->objects[i] = g->data[at[i]];
        }
        return finish(out, UEFA_FACTORY_ALREADY_GENERIC);
    }
    for (i = 0; i < n; ++i) old[i] = g->data[i];
    for (i = 0; i < 3; ++i) {
        // Source objects must be freshly constructed at setup, not a loaded
        // season with matches/stages or already-live owned settings.
        if (*((const byte *)old[at[i]] + 0xD4) != 0) return finish(out, UEFA_FACTORY_BAD_GROUP);
    }
    status = UEFA_FACTORY_ALLOCATION_FAILED;
    for (i = 0; i < 4; ++i) {
        memory = api->allocate(0x240);
        if (!memory) goto failed;
        made[i] = api->construct(memory, NULL, uids[i], kinds[i], -1);
        if (!made[i]) {
            api->release_unconstructed(memory, 0x240);
            status = UEFA_FACTORY_CONSTRUCTION_FAILED;
            goto failed;
        }
        if (made[i] != memory || uid_of(made[i]) != uids[i] || *(void ***)made[i] != api->base_vtable) {
            // A verified constructor should never return another allocation.
            // Keep ambiguous ownership intact and refuse publication.
            out->objects[i] = made[i];
            return finish(out, UEFA_FACTORY_CONSTRUCTION_FAILED);
        }
        // FM08 +C8..CB, not the FM07 +81 window. Conference follows EL.
        memcpy((byte *)made[i] + 0xC8, (byte *)old[at[i == 3 ? 1 : i]] + 0xC8, 4);
    }
    // Let the native Add grow its storage BEFORE changing existing entries.
    // Re-read g->data afterwards; native allocation may move the buffer.
    ((uefa_array_add)g->vtable[0])(g, NULL, &made[3]);
    out->after_count = g->count;
    if (g->count != n + 1 || !g->data || g->data[n] != made[3]) {
        int unchanged = g->count == n && g->data;
        for (j = 0; unchanged && j < n; ++j) unchanged = g->data[j] == old[j];
        if (unchanged) { status = UEFA_FACTORY_APPEND_REFUSED; goto failed; }
        // An unexpected partial native mutation is terminal for this setup.
        // Do not free objects which might now be referenced by the collection.
        for (j = 0; j < 4; ++j) out->objects[j] = made[j];
        return finish(out, UEFA_FACTORY_APPEND_INCONSISTENT);
    }
    for (i = 0; i < n; ++i) if (g->data[i] != old[i]) {
        for (j = 0; j < 4; ++j) out->objects[j] = made[j];
        return finish(out, UEFA_FACTORY_APPEND_INCONSISTENT);
    }
    for (i = 0; i < 3; ++i) g->data[at[i]] = made[i];
    for (i = 0; i < 4; ++i) out->objects[i] = made[i];
    // The inert generic Intertoto has no stage XML and hence no matches. Its
    // native UID remains available for stock lookups and historical records.
    // Destruction frees native memory, never filesystem resources.
    for (i = 0; i < 3; ++i) destroy(old[at[i]]);
    return finish(out, UEFA_FACTORY_OK);
failed:
    for (j = 0; j < 4; ++j) if (made[j]) destroy(made[j]);
    return finish(out, status);
}

static int select_teams(void *array, void *database,
    uefa_team_lookup lookup, const int *uids, int count)
{
    void **vt, *teams[UEFA_QUALIFIER_MAX_TEAMS];
    int i, j;
    if (!array || !database || !lookup || !uids || count < 2 || count > UEFA_QUALIFIER_MAX_TEAMS
        || *(short *)((byte *)array + 8) != 0) return 0;
    vt = *(void ***)array;
    if (!vt || !vt[0]) return 0;
    for (i = 0; i < count; ++i) {
        if (uids[i] <= 0) return 0;
        for (j = 0; j < i; ++j) if (uids[i] == uids[j]) return 0;
        teams[i] = lookup(database, NULL, uids[i]);
        if (!teams[i] || uid_of(teams[i]) != uids[i]) return 0;
    }
    for (i = 0; i < count; ++i) {
        ((uefa_array_add)vt[0])(array, NULL, &teams[i]);
        if (*(short *)((byte *)array + 8) != i + 1) return 0;
    }
    return 1;
}

int __cdecl fm08_uefa_select_entrants(void *array, void *database,
    uefa_team_lookup lookup, const int *uids, int count)
{ return count == 36 && select_teams(array, database, lookup, uids, count); }

int __cdecl fm08_uefa_select_knockout(void *array, void *database,
    uefa_team_lookup lookup, const int *uids, int count)
{ return (count == 2 || count == 4 || count == 8 || count == 16) && select_teams(array, database, lookup, uids, count); }

int __cdecl fm08_uefa_select_qualifier(void *array, void *database,
    uefa_team_lookup lookup, const int *uids, int count)
{ return count >= 2 && count <= UEFA_QUALIFIER_MAX_TEAMS && !(count & 1)
    && select_teams(array, database, lookup, uids, count); }
