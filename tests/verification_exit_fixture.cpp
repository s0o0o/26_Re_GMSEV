#include <cstdlib>
#include <cstdio>
int main(int argc,char** argv){std::puts("fixture stdout");std::fputs("fixture stderr\n",stderr);return argc==2?std::atoi(argv[1]):0;}
