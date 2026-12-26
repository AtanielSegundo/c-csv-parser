/* 

AUTHORS      : Ataniel Segundo, Omar Khayyam Ravenhurst
Last Updated : 29/11/2026
Version      : 0.3.0

*/

#ifndef ABRA_ARGS_H

#define ABRA_ARGS_H

#include "abra_utils.h"
#include <stdio.h> 
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

typedef enum {
    ARG_TYPE_STRING ,
    ARG_TYPE_PATH   ,
    
    ARG_TYPE_INTEGER,
    ARG_TYPE_FLOAT  ,
    
    ARG_TYPE_BOOL   ,
    ARG_TYPE_STORE_TRUE,

    ARG_TYPE_COUNT
} arg_type_t;

const char* _arg_type_to_str[] = {
    [ARG_TYPE_STRING]  = "STRING",
    [ARG_TYPE_INTEGER] = "INTEGER",
    [ARG_TYPE_FLOAT]   = "FLOAT",
    [ARG_TYPE_BOOL]    = "BOOL"
};

const char* arg_type_to_str(arg_type_t type){
    return _arg_type_to_str[type];
}

typedef struct {
    char   prog_name[256];
    size_t count;
    char** items;
} ArgList;

ArgList args_init(int argc, char** argv){
    ArgList _arg_list = {0};
    snprintf(_arg_list.prog_name,sizeof(_arg_list.prog_name),"%s",argv[0]);   
    _arg_list.count = argc - 1;
    if (_arg_list.count > 0){
        _arg_list.items = (argv + 1);
    } else {
        _arg_list.items = NULL;
    }
    return _arg_list;
}

bool _parse_cstring_as(char* cstring, arg_type_t type, void* dst){
    if (dst == NULL){
        // TODO: Add Some Debug Info
        return false;
    }
    switch (type)
    {
        case ARG_TYPE_STRING:
            // This Maybe Seg Fault, But for now is good enough
            sprintf((char*)dst, "%s", cstring);
            return true;
        case ARG_TYPE_PATH:
            int size = snprintf((char*)dst, sizeof(path_t), "%s", cstring);
            if (size >= sizeof(path_t) || size <= 0){
                return false;
            }
            return true;
        case ARG_TYPE_STORE_TRUE:
            bool* _dst = (bool*)dst;    
            *_dst = true;
            return true;
        default:
            TODO("Type %s Not Implemented Yet",arg_type_to_str(type));
            break;
    }
};

bool parse_nth_arg(ArgList* list,size_t n,arg_type_t t,void* dst){
    n = n - 1; // N starts at 1.., so need to be maped to 0..
    if (n >= list->count || list->items == NULL){
        return false;
    }

    char* s = list->items[n];

    bool result = _parse_cstring_as(s, t, dst);  

    return result;
}

/*
    given: list := ["name.exe","--n","10"] 
    
    parse_arg_flag(&list,"--n",ARG_INTEGER,&n) => true  ... n <- 10
    parse_arg_flag(&list,"--a",ARG_INTEGER,&a) => false ... a <- a
*/ 

size_t get_flag_value_idx(ArgList* list,const char* flag){
    size_t flag_arg_val_idx = -1;
    for (size_t i = 0; i < list->count; i++)
    {
        if (strcmp(list->items[i],flag) == 0){
            flag_arg_val_idx = i + 1;
            break;
        }
    }
    return flag_arg_val_idx;
}

bool parse_flag_arg(ArgList* list,const char* flag,arg_type_t t,void* dst){
    size_t flag_arg_val_idx = get_flag_value_idx(list,flag);
    
    if (flag_arg_val_idx > 0){
        char* s = list->items[flag_arg_val_idx];

        bool result = _parse_cstring_as(s, t, dst);  

        return result;
    }
    
    return false;
}

bool parse_flag_bool(ArgList* list,const char* flag){
    size_t flag_arg_val_idx = get_flag_value_idx(list,flag);
    
    if (flag_arg_val_idx > 0){
        char* s = list->items[flag_arg_val_idx];
        bool _temp   = false;  
        bool result  = _parse_cstring_as(s, ARG_TYPE_STORE_TRUE, &_temp);  

        return result;
    }
    
    return false;
}


#endif