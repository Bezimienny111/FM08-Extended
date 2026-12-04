#pragma once
#define FM08_UEFA_RULES_MAGIC 0x31555244u
#define FM08_UEFA_DISPLAY_BUNDLE_MAGIC 0x32424455u
#pragma pack(push,4)
typedef struct {unsigned int magic,abi,bytes,seasons,countries,policy,reserved[2];} fm08_uefa_rules_header;
typedef struct {int season,nation,rank,places[3],league,reserved;} fm08_uefa_rules_row;
#pragma pack(pop)
typedef struct {const fm08_uefa_rules_header *header;const fm08_uefa_rules_row *rows;} fm08_uefa_rules_view;
typedef struct {fm08_uefa_rules_row row;unsigned int epoch,token,generation;int polish;} fm08_uefa_rules_prepared;
int __cdecl fm08_uefa_rules_open(const void *,unsigned int,fm08_uefa_rules_view *);
int __cdecl fm08_uefa_rules_find(const fm08_uefa_rules_view *,int,int,fm08_uefa_rules_row *);
