#include "spectrum.hpp"
#include <iostream>
int main(){
    if(parse("Header\nx,y\n1,2\n2,3")!=Table{{1,2},{2,3}} ||
       parse("1,2;2,5\n2,2;4,5")!=Table{{1.2,2.5},{2.2,4.5}} ||
       parse("1\t2\t3\n4\t5\t6")!=Table{{1,2,3},{4,5,6}} ||
       parse("1  2e3\n2  -4")!=Table{{1,2000},{2,-4}} ||
       parse("123\n4\n5",1)!=Table{{4},{5}} || !parse("header").empty()) return 1;
    std::cout<<"Parser checks passed\n";
}
