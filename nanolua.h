#ifndef NANOLUA_H
#define NANOLUA_H

/* LUA DEFINES */

#define NL_LUA_TNONE               (-1)
#define NL_LUA_TNIL                0
#define NL_LUA_TBOOLEAN            1
#define NL_LUA_TLIGHTUSERDATA      2
#define NL_LUA_TNUMBER             3
#define NL_LUA_TSTRING             4
#define NL_LUA_TTABLE              5
#define NL_LUA_TFUNCTION           6
#define NL_LUA_TUSERDATA           7
#define NL_LUA_TTHREAD             8

/* BASIC TYPES */

typedef int nl_Integer_t;

typedef struct {
	char *m_data;
	int m_len;
} nl_String_t;

typedef struct {
	char *m_data;
    int m_elemsize;
    int m_size;
} nl_List_t;

/* PARSER TYPES */

typedef struct {
	char* m_data;
	int m_len;
	int m_ptr;
} nl_Bytestream_t;

/* LUA TYPES */

typedef double nl_LuaNumber_t;

typedef struct {
    int m_type; // LUA_TNIL, LUA_TBOOLEAN, LUA_TNUMBER, LUA_TSTRING
    union {
        int b;
        nl_LuaNumber_t num;
        nl_String_t str;
    } m_val;
} nl_LuaValue_t;

typedef struct {
    nl_String_t m_name;
    nl_Integer_t m_startpc;
	nl_Integer_t m_endpc;
} nl_LuaLocalVar_t;

/* LUA VM */

typedef struct {
	int m_magic;
	char m_version;
	char m_format;
	char m_endianness;
	char m_int_s;
	char m_size_s;
	char m_inst_s;
	char m_luanum_s;
	char m_integral_f;
} nl_LuaBinHeader_t;

typedef struct {
	nl_String_t m_source;
	nl_Integer_t m_linedef;
	nl_Integer_t m_lastlinedef;
	char m_upval_n;
	char m_param_n;
	char m_vararg_f;
	char m_stack_s;
	nl_List_t m_inst;
	nl_List_t m_const;
	nl_List_t m_funcs;
	
	nl_List_t m_lines;
	nl_List_t m_locals;
	nl_List_t m_upvals;
} nl_LuaFuncBlock_t;

/* LUA VM FUNCTIONS */

int nl_loadbin(char *bin, int len);

#endif /* NANOLUA_H */


#ifdef NANOLUA_IMPL

#include "nostd_utils.h"
#include <stdio.h>
#include <stdlib.h>

/* STRING FUNCTIONS */

nl_String_t nl_str_new(char *data, int len) {
	nl_String_t str; // TODO: custom malloc
	str.m_len = len;
	str.m_data = malloc(len); // TODO: custom malloc
	if (!str.m_data) {
		str.m_len = 0;
		return str;
	}
	if (len > 0 && data) { ns_memcpy(str.m_data, data, len); }
	return str;
}

void nl_str_free(nl_String_t *str) {
	free(str->m_data);
	str->m_len = 0;
}

/* LIST FUNCTIONS */

nl_List_t nl_list_new(void* data, int size, int elemsize) {
	nl_List_t list;
	list.m_elemsize = elemsize;
	list.m_size = size;
	list.m_data = malloc(elemsize * size); // TODO: custom malloc
	if (!list.m_data) {
		list.m_size = 0;
		return list;
	}
	if (size > 0 && data) { ns_memcpy(list.m_data, data, elemsize * size); }
	return list;
}

void *nl_list_get(nl_List_t *list, int idx) {
	if (idx < 0 || idx >= list->m_size) { return NULL; }
	return list->m_data + (idx * list->m_elemsize);
}

void nl_list_set(nl_List_t *list, int idx, void* elem) {
	if (idx < 0 || idx >= list->m_size) { return; }
	char *dst = list->m_data + (idx * list->m_elemsize);
	ns_memcpy(dst, elem, list->m_elemsize);
}

void nl_list_free(nl_List_t *list) {
	free(list->m_data);
	list->m_size = 0;
}

/* BYTESTREAM PARSER FUNCTIONS */

nl_Bytestream_t *nl_bs_init(char *data, int len) {
	nl_Bytestream_t *stream = malloc(sizeof(nl_Bytestream_t));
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

int nl_bs_parse(nl_Bytestream_t *stream, void *dst, int size) {
	if (stream->m_ptr + size > stream->m_len) {
		return 1;
	}
	ns_memcpy((char*)(dst), stream->m_data + stream->m_ptr, size);
	stream->m_ptr += size;
	return 0;
}

void *nl_bs_rawptr(nl_Bytestream_t *stream, int size) {
	if (stream->m_ptr + size > stream->m_len) {
		return NULL;
	}
	void *tmp = stream->m_data + stream->m_ptr;
	stream->m_ptr += size;
	return tmp;
}

/* LUA VM FUNCTIONS */

nl_LuaFuncBlock_t nl_parsefunc(nl_Bytestream_t *stream) {
	nl_LuaFuncBlock_t funcblock;

	int srclen;
	nl_bs_parse(stream, &srclen, sizeof(int));
	void* strptr = nl_bs_rawptr(stream, srclen);
	funcblock.m_source = nl_str_new((char*)strptr, srclen);
	
	nl_bs_parse(stream, &(funcblock.m_linedef), sizeof(nl_Integer_t));
	nl_bs_parse(stream, &(funcblock.m_lastlinedef), sizeof(nl_Integer_t));
	
	nl_bs_parse(stream, &(funcblock.m_upval_n), sizeof(char));
	nl_bs_parse(stream, &(funcblock.m_param_n), sizeof(char));
	nl_bs_parse(stream, &(funcblock.m_vararg_f), sizeof(char));
	nl_bs_parse(stream, &(funcblock.m_stack_s), sizeof(char));
	
	int listlen;
	void *listptr;
	
	/* instruction list */
	nl_bs_parse(stream, &listlen, sizeof(int));
	listptr = nl_bs_rawptr(stream, listlen * sizeof(int));
	funcblock.m_inst = nl_list_new((void*)listptr, listlen, sizeof(int));
	
	/* constant list */
	nl_bs_parse(stream, &listlen, sizeof(int));
	funcblock.m_const = nl_list_new(NULL, listlen, sizeof(nl_LuaValue_t));
	for (int i = 0; i < listlen; i++) {
		char tag;
		nl_bs_parse(stream, &tag, sizeof(char));
		if (tag == NL_LUA_TNIL) { 
			nl_LuaValue_t value;
			value.m_type = NL_LUA_TNIL;
			nl_list_set(&(funcblock.m_const), i, &value);
		}
		else if (tag == NL_LUA_TBOOLEAN) { 
			nl_LuaValue_t value;
			value.m_type = NL_LUA_TBOOLEAN;
			nl_bs_parse(stream, &(value.m_val.b), sizeof(char));
			nl_list_set(&(funcblock.m_const), i, &value);
		}
		else if (tag == NL_LUA_TNUMBER) { 
			nl_LuaValue_t value;
			value.m_type = NL_LUA_TNUMBER;
			nl_bs_parse(stream, &(value.m_val.num), sizeof(nl_LuaNumber_t));
			nl_list_set(&(funcblock.m_const), i, &value);
		}
		else if (tag == NL_LUA_TSTRING) { 
			int strlen;
			void *strptr;
			nl_bs_parse(stream, &strlen, sizeof(int));
			strptr = nl_bs_rawptr(stream, strlen);
			nl_String_t str = nl_str_new((char*)strptr, strlen);
			
			nl_LuaValue_t value;
			value.m_type = NL_LUA_TSTRING;
			value.m_val.str = str;
			nl_list_set(&(funcblock.m_const), i, &value);
		}
	}
	
	/* function list */
	nl_bs_parse(stream, &listlen, sizeof(int));
	funcblock.m_funcs = nl_list_new(NULL, listlen, sizeof(nl_LuaFuncBlock_t));
	for (int i = 0; i < listlen; i++) {
		nl_LuaFuncBlock_t subfunc = nl_parsefunc(stream);
		nl_list_set(&(funcblock.m_funcs), i, &subfunc);
	}
	
	/* lines list */
	nl_bs_parse(stream, &listlen, sizeof(int));
	listptr = nl_bs_rawptr(stream, listlen * sizeof(int));
	funcblock.m_lines = nl_list_new((void*)listptr, listlen, sizeof(nl_Integer_t));
	
	/* local list */
	nl_bs_parse(stream, &listlen, sizeof(int));
	funcblock.m_locals = nl_list_new(NULL, listlen, sizeof(nl_LuaLocalVar_t));
	for (int i = 0; i < listlen; i++) {
		int strlen;
		void *strptr;
		nl_bs_parse(stream, &strlen, sizeof(int));
		strptr = nl_bs_rawptr(stream, strlen);
		nl_String_t str = nl_str_new((char*)strptr, strlen);
		
		nl_LuaLocalVar_t locvar;
		locvar.m_name = str;
		nl_bs_parse(stream, &locvar.m_startpc, sizeof(int));
		nl_bs_parse(stream, &locvar.m_endpc, sizeof(int));
		nl_list_set(&(funcblock.m_locals), i, &locvar);
	}
	
	/* upvalue list */
	nl_bs_parse(stream, &listlen, sizeof(int));
	funcblock.m_upvals = nl_list_new(NULL, listlen, sizeof(nl_String_t));
	for (int i = 0; i < listlen; i++) {
		int strlen;
		void *strptr;
		nl_bs_parse(stream, &strlen, sizeof(int));
		strptr = nl_bs_rawptr(stream, strlen);
		nl_String_t str = nl_str_new((char*)strptr, strlen);
		
		nl_list_set(&(funcblock.m_upvals), i, &str);
	}
	
#ifdef NL_DEBUG
	
	printf("src len: %d, src name: ", funcblock.m_source.m_len);
	for (int i = 0; i < funcblock.m_source.m_len; i++) {
		printf("%c", funcblock.m_source.m_data[i]);
	}
	printf("\n");
	
	printf("inst len: %d, inst list: ", funcblock.m_inst.m_size);
	for (int i = 0; i < funcblock.m_inst.m_size; i++) {
		printf("%d ", *((int*)(nl_list_get(&(funcblock.m_inst), i))));
	}
	printf("\n");
	
	printf("const len: %d, const list:\n", funcblock.m_const.m_size);
	for (int i = 0; i < funcblock.m_const.m_size; i++) {
		nl_LuaValue_t *value = (nl_LuaValue_t*)nl_list_get(&(funcblock.m_const), i);
		
		char tag = value->m_type;

		if (tag == NL_LUA_TNIL) { printf("nil: (nil)\n"); continue; }
		else if (tag == NL_LUA_TBOOLEAN) { 
			printf("bool: %c\n", value->m_val.b ? 't' : 'f'); 
		}
		else if (tag == NL_LUA_TNUMBER) { 
			printf("number: %f\n", value->m_val.num); 
		}
		else if (tag == NL_LUA_TSTRING) { 
			printf("string: ");
			for (int j = 0; j < value->m_val.str.m_len; j++) {
				printf("%c", value->m_val.str.m_data[j]);
			}
			printf("\n");
		}
	}
	printf("\n");
	
	printf("lines len: %d, lines list: ", funcblock.m_lines.m_size);
	for (int i = 0; i < funcblock.m_lines.m_size; i++) {
		printf("%d\n", *((nl_Integer_t*)(nl_list_get(&(funcblock.m_lines), i))));
	}
	printf("\n");
	
	printf("locals len: %d, locals list: ", funcblock.m_locals.m_size);
	for (int i = 0; i < funcblock.m_locals.m_size; i++) {
		nl_LuaLocalVar_t locvar = *((nl_LuaLocalVar_t*)(nl_list_get(&(funcblock.m_locals), i)));
		for (int j = 0; j < locvar.m_name.m_len; j++) {
			printf("%c", locvar.m_name.m_data[j]);
		}
		printf(" %d %d\n", locvar.m_startpc, locvar.m_endpc);
	}
	printf("\n");
	
	printf("upvals len: %d, upvals list: ", funcblock.m_upvals.m_size);
	for (int i = 0; i < funcblock.m_upvals.m_size; i++) {
		nl_String_t upval = *((nl_String_t*)(nl_list_get(&(funcblock.m_upvals), i)));
		for (int j = 0; j < upval.m_len; j++) {
			printf("%c", upval.m_data[j]);
		}
		printf("\n");
	}
	printf("\n");
	
#endif
	
	return funcblock;
}

int nl_loadbin(char *bin, int len) {
	nl_Bytestream_t *stream;
	stream = nl_bs_init(bin, len);
	
	nl_LuaBinHeader_t header;
	nl_bs_parse(stream, &header, sizeof(nl_LuaBinHeader_t));

	printf("%02X %02X %02X %02X %02X %02X %02X %02X %02X\n", header.m_magic, header.m_version, header.m_format, header.m_endianness, header.m_int_s, header.m_size_s, header.m_inst_s, header.m_luanum_s, header.m_integral_f);

	nl_LuaFuncBlock_t mainfunc = nl_parsefunc(stream);

	return 0;
}

#undef NANOLUA_IMPL
#endif /* NANOLUA_IMPL */

