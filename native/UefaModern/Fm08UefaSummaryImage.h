#pragma once
#define FM08_UEFA_SUMMARY_MAGIC 0x31534155u
#define FM08_UEFA_SUMMARY_MAX_BYTES (8u*1024u*1024u)
#pragma pack(push,4)
typedef struct {unsigned int magic,abi,bytes,seasons,countries,entries,notices,reserved;} fm08_uefa_summary_header;
typedef struct {
    int season,nation,domestic_source,main_cup_winner,league_cup_winner,eps_rank;
    unsigned int eps_points_low;int eps_points_high,eps_access_rank;
    int cl_direct,cl_qualifying,el_direct,el_qualifying,cf_direct,cf_qualifying,reserved;
} fm08_uefa_summary_country;
typedef struct {int season,nation,team,cup,seed,league_position,holder_title,holder_via_domestic;} fm08_uefa_summary_entry;
typedef struct {
    int season,nation,kind,team,cup,from_seed,to_seed,detail1,detail2;
    unsigned int points_low;int points_high,reserved;
} fm08_uefa_summary_notice;
#pragma pack(pop)
typedef struct {
    const fm08_uefa_summary_header *header;
    const int *seasons;
    const fm08_uefa_summary_country *countries;
    const fm08_uefa_summary_entry *entries;
    const fm08_uefa_summary_notice *notices;
} fm08_uefa_summary_view;
/* Pure read-only DISPLAY transport. Not a .uefa/save schema and not a publisher.
 * Caller retains the immutable buffer through the view's entire lifetime.
 * Native world/epoch/token binding and actual renderer integration are separate. */
int __cdecl fm08_uefa_summary_open(const void *,unsigned int,fm08_uefa_summary_view *);
int __cdecl fm08_uefa_summary_country_at(const fm08_uefa_summary_view *,int,int,fm08_uefa_summary_country *);
int __cdecl fm08_uefa_summary_entries_at(const fm08_uefa_summary_view *,int,int,const fm08_uefa_summary_entry **);
int __cdecl fm08_uefa_summary_notices_at(const fm08_uefa_summary_view *,int,int,const fm08_uefa_summary_notice **);
