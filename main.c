#include <stdio.h>
#include <stdlib.h>

#define NANOLUA_IMPL
#define NL_DEBUG
#include "nanolua.h"

long read_file(char *file, char **data) {
	FILE *fp;
	char *i_buff;
	long fsize;
	
	fp = fopen(file, "rb");
	if (fp == NULL) { printf("cant open file %s\n", file); return 0; }
	
	fseek(fp, 0, SEEK_END);
	fsize = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	
	i_buff = malloc(fsize);                     
	
	if(i_buff == NULL) { return 0; }
	
	if (fread(i_buff, sizeof(char), fsize, fp) != fsize) { return 0; }
	
	*data = i_buff;
	return fsize;
}

int main() {
	char *luabin;
	long binsize;
	
	binsize = read_file("luac.out", &luabin);
	nl_loadbin(luabin, (int)binsize);
}