#include <stdio.h>
#include <math.h>

#include "abra_utils.h"

const f64 pi = 3.14159265358979323846;

Define_Type(Option,Vec(f64));

Define_Type(Tuple,int,int);

Define_Type(Tuple,int,int,int,int);

Define_Type(Taged(Tuple),
            RGBA,
            Field(int,r),
            Field(int,g),
            Field(int,b),
            Field(f64,alpha)
);

Define_Type(Taged(Vec),CSVRows,String);

Define_Type(Hashmap,cstr,f64);

Option(i32) _mmap_test(f64 v){
    return (v > 5.0) ? Some(32) : None(i32);
}

int main(int argc, char** argv){

    Hashmap(cstr,f64) h_test = {0};

    hashmap_insert(cstr,f64,&h_test,"test",0.2);

    Option(f64) maybe = hashmap_get(cstr,f64,&h_test,"test1");

    Vec(f64) real_nums = {0};
    CSVRows  test = {0};

    Tuple(int,int,int,int) tup = {0};
    RGBA col = {255,255,0, 0.2};
    
    dbg_tuple(col,4);

    vec_append_range_with_step(&real_nums,0.0,2*pi,pi/4.0);
        
    vec_automap(&real_nums,cos);

    dbg(real_nums);    

    dbg(vec_pop(&real_nums,f64).value);
        
    dbg(real_nums);
    
    dbg(vec_pop(&real_nums,f64).value);
    
    dbg(real_nums);
}