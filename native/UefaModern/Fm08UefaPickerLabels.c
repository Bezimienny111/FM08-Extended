#include "Fm08UefaPickerLabels.h"
#include <windows.h>
#include <string.h>

typedef unsigned char byte;
typedef char picker_label_x86_only[sizeof(void *)==4?1:-1];

static int resolve(const fm08_uefa_picker_view *view,int row,const byte *stage,
    const byte *original,const void *parent,const fm08_uefa_picker_label_api *api,const void **out)
{
    const byte *array,*candidate=NULL;const byte *const *data;const void *vt;
    const fm08_uefa_picker_row *entry;int native_stage,count,capacity,i,found=0,original_found=0;
    if(!api||api->abi!=1||!api->ready||!api->competition||!api->names||!api->name_vtable
        ||!api->array_vtable||!api->stage_vtable||!stage||!original||!out
        ||!fm08_uefa_picker_to_native(view,row,&native_stage))return -1;
    entry=&view->rows[row];
    if(parent!=api->competition||*(const int *)((const byte *)parent+0x14)!=view->competition_uid
        ||*(const void *const *)stage!=api->stage_vtable||(signed char)stage[0x18]!=native_stage
        ||*(const void *const *)(stage+0x30)!=parent||api->ready(api->context,parent,stage)!=1)return -1;
    array=api->names;vt=*(const void *const *)array;
    data=*(const byte *const *const *)(array+4);count=*(const int *)(array+8);capacity=*(const int *)(array+12);
    if(vt!=api->array_vtable||count<185||count>4096||capacity<count||capacity>4096||!data)return -1;
    /* Search by UID: an SI-normalized index need not be UID-1. Every checked
     * record retains its actual position/index; ambiguous aliases refuse. */
    for(i=0;i<count;++i){
        const byte *name=data[i];int uid;
        if(!name||*(const void *const *)name!=api->name_vtable||*(const int *)(name+0x18)!=i)return -1;
        uid=*(const int *)(name+0x14);if(uid<=0)return -1;
        if(name==original){if(uid!=entry->native_name_uid)return -1;++original_found;}
        if(uid==entry->native_name_uid&&name!=original)return -1;
        if(uid==entry->display_name_uid){candidate=name;++found;}
    }
    if(original_found!=1||found>1)return -1;
    if(*(const void *const *)array!=vt||*(const void *const *const *)(array+4)!=(const void *const *)data
        ||*(const int *)(array+8)!=count||*(const int *)(array+12)!=capacity
        ||*(const void *const *)(stage+0x30)!=parent||api->ready(api->context,parent,stage)!=1)return -1;
    if(!found)return 0;*out=candidate;return 1;
}
int __cdecl fm08_uefa_picker_label(const fm08_uefa_picker_view *view,int row,
    const void *stage,const void *original,const void *parent,const fm08_uefa_picker_label_api *api,const void **out)
{
    __try{return resolve(view,row,stage,original,parent,api,out);}
    __except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
