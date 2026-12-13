#ifndef NANOLUA_H
#define NANOLUA_H

/* BASIC TYPES */

typedef int nl_Integer;

typedef struct nl_String {
	char *m_data;
	int m_len;
} nl_String;

typedef struct nl_List {
	char *m_data;
    int m_elemsize;
    int m_size;
} nl_List;

/* LUA TYPES */

typedef struct nl_Bytestream {
	char* m_data;
	int m_len;
	int m_ptr;
} nl_Bytestream;

typedef struct nl_LuaBinHeader {
	int m_magic;
	char m_version;
	char m_format;
	char m_endianness;
	char m_int_s;
	char m_size_s;
	char m_inst_s;
	char m_luanum_s;
	char m_integral_f;
} nl_LuaBinHeader;

typedef struct nl_LuaFuncBlock {
	nl_String m_source;
	nl_Integer m_linedef;
	nl_Integer m_lastlinedef;
	char m_upval_n;
	char m_param_n;
	char m_vararg_f;
	char m_stack_s;
	nl_List m_inst;
	nl_List m_const;
	nl_List m_pfn;
} nl_LuaFuncBlock;

int nl_loadbin(char *bin, int len);

#endif /* NANOLUA_H */


#ifdef NANOLUA_IMPL

#include "nostd_utils.h"
#include <stdio.h>
#include <stdlib.h>

/* STRING FUNCTIONS */

nl_String nl_str_new(char *data, int len) {
	nl_String str; // TODO: custom malloc
	str.m_len = len;
	str.m_data = malloc(len); // TODO: custom malloc
	if (!str.m_data) {
		str.m_len = 0;
		return str;
	}
	if (len > 0 && data && str.m_data) { ns_memcpy(str.m_data, data, len); }
	return str;
}

void nl_str_free(nl_String *str) {
	free(str->m_data);
}

/* LIST FUNCTIONS */

nl_List nl_list_new(void* data, int size, int elemsize) {
	nl_List list;
	list.m_elemsize = elemsize;
	list.m_size = size;
	list.m_data = malloc(elemsize * size); // TODO: custom malloc
	if (!list.m_data) {
		list.m_size = 0;
		return list;
	}
	ns_memcpy(list.m_data, data, elemsize * size);
	return list;
}

void *nl_list_get(nl_List *list, int idx) {
	if (idx < 0 || idx >= list->m_size) { return NULL; }
	return list->m_data + (idx * list->m_elemsize);
}

void nl_list_set(nl_List *list, int idx, void* elem) {
	if (idx < 0 || idx >= list->m_size) { return; }
	char *dst = list->m_data + ((size_t)idx * list->m_elemsize);
	ns_memcpy(dst, elem, list->m_elemsize);
}

void nl_list_free(nl_List *list) {
	free(list->m_data);
	free(list);
}

/* BYTESTREAM PARSER FUNCTIONS */

nl_Bytestream *nl_bs_init(char *data, int len) {
	nl_Bytestream *stream = malloc(sizeof(nl_Bytestream));
	if (!stream) { return NULL; }
	stream->m_len = len;
	stream->m_ptr = 0;
	stream->m_data = malloc(len); // TODO: custom malloc
	if (!stream->m_data) {
		free(stream);
		return NULL;
	}
	ns_memcpy(stream->m_data, data, len);
	return stream;
}

int nl_bs_parse(nl_Bytestream *stream, void *dst, int size) {
	if (stream->m_ptr + size > stream->m_len) {
		return 1;
	}
	ns_memcpy((char*)(dst), stream->m_data + stream->m_ptr, size);
	stream->m_ptr += size;
	return 0;
}

void *nl_bs_rawptr(nl_Bytestream *stream, int size) {
	if (stream->m_ptr + size > stream->m_len) {
		return NULL;
	}
	void *tmp = stream->m_data + stream->m_ptr;
	stream->m_ptr += size;
	return tmp;
}

/* LUA VM FUNCTIONS */

int nl_loadbin(char *bin, int len) {
	nl_Bytestream *stream;
	stream = nl_bs_init(bin, len);
	
	nl_LuaBinHeader header;
	nl_bs_parse(stream, &header, sizeof(nl_LuaBinHeader));

	printf("%02X %02X %02X %02X %02X %02X %02X %02X %02X\n", header.m_magic, header.m_version, header.m_format, header.m_endianness, header.m_int_s, header.m_size_s, header.m_inst_s, header.m_luanum_s, header.m_integral_f);

	nl_LuaFuncBlock mainfunc;

	int srclen;
	nl_bs_parse(stream, &srclen, sizeof(int));
	void* strptr = nl_bs_rawptr(stream, srclen);
	mainfunc.m_source = nl_str_new((char*)strptr, srclen);
	
	nl_bs_parse(stream, &(mainfunc.m_linedef), sizeof(nl_Integer));
	nl_bs_parse(stream, &(mainfunc.m_lastlinedef), sizeof(nl_Integer));
	
	nl_bs_parse(stream, &(mainfunc.m_upval_n), sizeof(char));
	nl_bs_parse(stream, &(mainfunc.m_param_n), sizeof(char));
	nl_bs_parse(stream, &(mainfunc.m_vararg_f), sizeof(char));
	nl_bs_parse(stream, &(mainfunc.m_stack_s), sizeof(char));
	
	int listlen;
	nl_bs_parse(stream, &listlen, sizeof(int));
	void* listptr = nl_bs_rawptr(stream, listlen);
	mainfunc.m_inst = nl_list_new((void*)listptr, listlen, 4);
	
	// nl_bs_parse(stream, &listlen, sizeof(int));
	// listptr = nl_bs_rawptr(stream, listlen);
	// mainfunc->m_source = nl_list_new((void*)listptr, listlen, 4);
	
	printf("src len: %d, src name: ", mainfunc.m_source.m_len);
	for (int i = 0; i < mainfunc.m_source.m_len; i++) {
		printf("%c", mainfunc.m_source.m_data[i]);
	}
	printf("\n");
	
	printf("inst len: %d, inst list: ", mainfunc.m_inst.m_size);
	for (int i = 0; i < mainfunc.m_inst.m_size; i++) {
		printf("%d ", *((int*)(nl_list_get(&(mainfunc.m_inst), i))));
	}
	printf("\n");

	return 0;
}

#undef NANOLUA_IMPL
#endif /* NANOLUA_IMPL */

