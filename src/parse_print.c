#include <stdio.h>
#include <stdbool.h>

#define ABRA_SUPPORT_DBG
#include "abra_utils.h"

#include "abra_args.h"

Define_Type(Taged(Vec),RawLinesCSV,String);
Define_Type(Taged(Vec),SplitedCSV,Vec(String));

Define_Type(Tuple,cstr,cstr,cstr,cstr);
Define_Type(Tuple,u64,cstr);

Define_Type(Tuple,usize,Vec(String));

int main(int argc, char** argv){
    ArgList args = args_init(argc,argv);
        
    path_t csv_path    = {0};
    path_t output_path = {0};
    
    bool res     = parse_nth_arg(&args,1,ARG_TYPE_PATH,&csv_path);
    bool verbose = parse_flag_bool(&args,"--verbose");
    
    if (!res) panic("[ERROR] Input CSV dont provided");
    
    //1. Check if file exist
    FILE* csv_descriptor = fopen(csv_path,"r");
    if (!csv_descriptor) panic("[ERROR] Cant open CSV: %s",csv_path);
    
    //2. Reading the CSV
    RawLinesCSV raw_csv   = {0};
    while (feof(csv_descriptor) == 0)
    {
        String _temp_string  = {0};
        bool row_end_reached = false;
        while (!row_end_reached)
        {
            char _temp_char = fgetc(csv_descriptor);
            row_end_reached = (_temp_char == '\n' || _temp_char == EOF);
            if (!row_end_reached)
                String_append_char(&_temp_string,_temp_char,1);
        }
        vec_append(&raw_csv,_temp_string);            
    }
    
    //3. File Info Part
    if (verbose){
        i64 file_size = get_file_size(csv_path);

        Tuple(u64, cstr) units[] = {
            { gb_to_bytes(1), "Gb"    },
            { mb_to_bytes(1), "Mb"    },
            { kb_to_bytes(1), "Kb"    },
            { 1,              "Bytes" },
        };

        double h_readable_size = (double)file_size;
        cstr   size_suffix     = "Bytes";

        for (usize i = 0; i < sizeof(units)/sizeof(*units); i++){
            u64 div; cstr sfx;
            tuple_unpack(Tuple(u64, cstr), units[i], div, sfx);
            if (file_size >=  div){
                h_readable_size = (double)file_size / (double)div;
                size_suffix     = sfx;
                break;
            }
        }

        println("[INFO] CSV Path: %s",csv_path);
        println("[INFO] CSV Line Count: %d",vec_len(&raw_csv));
        println("[INFO] CSV File Size: %.1lf %s",h_readable_size,size_suffix);
    }

    dbg_vec(raw_csv);

    //4. Raw Csv -> Splited by ',' Csv
    SplitedCSV splited_csv = {0};
    
    vec_foreach(String,&raw_csv, str){
        Vec(String) _temp_split_parts = {0};
        String_split(str,",",&_temp_split_parts);
        vec_append(&splited_csv,_temp_split_parts);
    }
    

    //5. Removing White Spaces from the data
    vec_foreach(Vec(String),&splited_csv, row){
        vec_apply_ptr(row,String_trim);
    }
    
    vec_enumerate_foreach(Vec(String),&splited_csv,idx,row){
        (idx == 0 
            ? printf("Row %d: \n\t",idx+1) 
            : printf("\nRow %d: \n\t",idx+1)
        );
        dbg_vec(*row);
    }

    fclose(csv_descriptor);
}  