#include <stdio.h>
#include <stdbool.h>

#define ABRA_SUPPORT_DBG
#include "abra_utils.h"

#include "abra_args.h"

//TODO: Use Dynamic Array Instead of Fixed Size Array
static char CSV_LINE_BUFFER[1024 * 1024];

typedef struct {
    usize count;
    usize capacity;
    cstr* items;
} RowsCSV;

int main(int argc, char** argv){
    ArgList args = args_init(argc,argv);
    
    
    path_t csv_path    = {0};
    path_t output_path = {0};
    
    bool res = parse_nth_arg(&args,1,ARG_TYPE_PATH,&csv_path);
    if (!res) panic("[ERROR] Input CSV dont provided");
    
    bool verbose =  parse_flag_bool(&args,"--verbose");

    //1. Check if file exist
    FILE* csv_descriptor = fopen(csv_path,"r");
    if (!csv_descriptor) panic("[ERROR] Cant open CSV: %s",csv_path);
    
    //2. Reading the CSV
    RowsCSV csv = {0};
    char* _line_readed = NULL; 
    while (
        (_line_readed = fgets(CSV_LINE_BUFFER,sizeof(CSV_LINE_BUFFER),csv_descriptor))
        != NULL
    )
    {
        size_t len = strlen(_line_readed);
        char* heap_line = calloc(len+1,sizeof(char));
        int count = snprintf(heap_line,len+1,"%s",_line_readed);
        if (count < (len)) panic("[ERROR] Writed %d of %d, when writing: \"%s\"",count,(len+1),_line_readed);
        vec_append(&csv,heap_line);
    }
    

    //3. File Info Part
    if (verbose){
        i64 file_size = get_file_size(csv_path);

        double h_readable_size = (double)file_size;
        char* size_suffix = "Gb";
        if (h_readable_size >= gb_to_bytes(1)){
            h_readable_size = h_readable_size / gb_to_bytes(1) ;
        } else if (h_readable_size >= mb_to_bytes(1)){
            size_suffix = "Mb";
            h_readable_size = h_readable_size / mb_to_bytes(1);
        } else if (h_readable_size >= kb_to_bytes(1)){
            size_suffix = "Kb";
            h_readable_size = h_readable_size / kb_to_bytes(1);
        } else {
            size_suffix = "Bytes";
        }

        println("[INFO] CSV Path: %s",csv_path);
        println("[INFO] CSV Line Count: %d",csv.count);
        println("[INFO] CSV File Size: %.1lf %s",h_readable_size,size_suffix);
    }

    dbg_vec(csv);

    fclose(csv_descriptor);
}   

/*

int main(int argc, char** argv){
    ArgList args = args_init(argc,argv);
    
    println("Program Name: %s", args.prog_name);
    
    path_t csv_path = {0};
    path_t output_path   = "dumped_parse_print.csv";
    bool verbose    = false;

    println("Csv Before: %s", csv_path);

    if (parse_nth_arg(&args,1,ARG_TYPE_PATH,&csv_path)){
        println("Csv After: %s", csv_path);
    } else {
        println("NO ARGS AVAILABLE");
    }

    if (parse_nth_arg(&args,2,ARG_TYPE_PATH,&csv_path)){
        println("Csv After: %s", csv_path);
    } else {
        println("NO ARGS AVAILABLE");
    }

    if (verbose = parse_flag_bool(&args,"--verbose")){
        println("Verbose Enabled : %d",verbose);
    } else {
        println("Verbose Disabled: %d",verbose);
    }

    if (parse_flag_arg(&args,"--output",ARG_TYPE_PATH,&output_path)){
        println("Output Path: %s",output_path);
    } else {
        println("Output Path: %s",output_path);
    }
   
}

*/