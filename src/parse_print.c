#include <stdio.h>
#include <stdbool.h>

#define ABRA_SUPPORT_DBG
#include "abra_utils.h"

#include "abra_args.h"

#include "abra_csv.h"

int main(int argc, char** argv){
    ArgList args = args_init(argc,argv);
        
    path_t csv_path    = {0};
    path_t output_path = {0};
    
    bool res     = parse_nth_arg(&args,1,ARG_TYPE_PATH,&csv_path);
    bool verbose = parse_flag_bool(&args,"--verbose");
    
    if (!res) panic("[ERROR] Input CSV dont provided");
    
    TableCSV table = read_csv_table(csv_path,None(HeaderCSV),None(isize)).ok;
    
    dbg_csv_table(&table);
}
