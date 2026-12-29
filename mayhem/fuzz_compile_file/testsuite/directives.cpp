#!/usr/bin/cpi
// CXX: g++-14
// CompileOptions[g++, clang++]: -O2 `echo -DX=1` $(pkg-config --cflags x)
// CompileOptions: -DY=2
int main(){}
