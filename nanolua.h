#ifndef NANOLUA_H
#define NANOLUA_H

/* LUA DEFINES */

#define NL_LUA_GET_OPCODE(i) ((i) & 0x3F)
#define NL_LUA_GETARG_A(i)   (((i) >> 6) & 0xFF)
#define NL_LUA_GETARG_C(i)   (((i) >> 14) & 0x1FF)
#define NL_LUA_GETARG_B(i)   (((i) >> 23) & 0x1FF)
#define NL_LUA_GETARG_Bx(i)  (((i) >> 14) & 0x3FFFF)
#define NL_LUA_GETARG_sBx(i) (GETARG_Bx(i) - 131071)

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

#define NL_LUA_MAXSTACK            250
#define NL_LUA_MAXFRAMES           64

typedef enum {
/*----------------------------------------------------------------------
name            args    description
------------------------------------------------------------------------*/
OP_MOVE,/*      A B     R(A) := R(B)                                    */
OP_LOADK,/*     A Bx    R(A) := Kst(Bx)                                 */
OP_LOADBOOL,/*  A B C   R(A) := (Bool)B; if (C) pc++                    */
OP_LOADNIL,/*   A B     R(A) := ... := R(B) := nil                      */
OP_GETUPVAL,/*  A B     R(A) := UpValue[B]                              */

OP_GETGLOBAL,/* A Bx    R(A) := Gbl[Kst(Bx)]                            */
OP_GETTABLE,/*  A B C   R(A) := R(B)[RK(C)]                             */

OP_SETGLOBAL,/* A Bx    Gbl[Kst(Bx)] := R(A)                            */
OP_SETUPVAL,/*  A B     UpValue[B] := R(A)                              */
OP_SETTABLE,/*  A B C   R(A)[RK(B)] := RK(C)                            */

OP_NEWTABLE,/*  A B C   R(A) := {} (size = B,C)                         */

OP_SELF,/*      A B C   R(A+1) := R(B); R(A) := R(B)[RK(C)]             */

OP_ADD,/*       A B C   R(A) := RK(B) + RK(C)                           */
OP_SUB,/*       A B C   R(A) := RK(B) - RK(C)                           */
OP_MUL,/*       A B C   R(A) := RK(B) * RK(C)                           */
OP_DIV,/*       A B C   R(A) := RK(B) / RK(C)                           */
OP_MOD,/*       A B C   R(A) := RK(B) % RK(C)                           */
OP_POW,/*       A B C   R(A) := RK(B) ^ RK(C)                           */
OP_UNM,/*       A B     R(A) := -R(B)                                   */
OP_NOT,/*       A B     R(A) := not R(B)                                */
OP_LEN,/*       A B     R(A) := length of R(B)                          */

OP_CONCAT,/*    A B C   R(A) := R(B).. ... ..R(C)                       */

OP_JMP,/*       sBx     pc+=sBx                                 */

OP_EQ,/*        A B C   if ((RK(B) == RK(C)) ~= A) then pc++            */
OP_LT,/*        A B C   if ((RK(B) <  RK(C)) ~= A) then pc++            */
OP_LE,/*        A B C   if ((RK(B) <= RK(C)) ~= A) then pc++            */

OP_TEST,/*      A C     if not (R(A) <=> C) then pc++                   */ 
OP_TESTSET,/*   A B C   if (R(B) <=> C) then R(A) := R(B) else pc++     */ 

OP_CALL,/*      A B C   R(A), ... ,R(A+C-2) := R(A)(R(A+1), ... ,R(A+B-1)) */
OP_TAILCALL,/*  A B C   return R(A)(R(A+1), ... ,R(A+B-1))              */
OP_RETURN,/*    A B     return R(A), ... ,R(A+B-2)      (see note)      */

OP_FORLOOP,/*   A sBx   R(A)+=R(A+2);
                        if R(A) <?= R(A+1) then { pc+=sBx; R(A+3)=R(A) }*/
OP_FORPREP,/*   A sBx   R(A)-=R(A+2); pc+=sBx                           */

OP_TFORLOOP,/*  A C     R(A+3), ... ,R(A+2+C) := R(A)(R(A+1), R(A+2)); 
                        if R(A+3) ~= nil then R(A+2)=R(A+3) else pc++   */ 
OP_SETLIST,/*   A B C   R(A)[(C-1)*FPF+i] := R(A+i), 1 <= i <= B        */

OP_CLOSE,/*     A       close all variables in the stack up to (>=) R(A)*/
OP_CLOSURE,/*   A Bx    R(A) := closure(KPROTO[Bx], R(A), ... ,R(A+n))  */

OP_VARARG/*     A B     R(A), R(A+1), ..., R(A+B-1) = vararg            */
} nl_LuaOpCode;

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

typedef struct nl_LuaFuncBlock_t nl_LuaFuncBlock_t;

typedef double nl_LuaNumber_t;

typedef struct {
    unsigned char m_isc;
    unsigned char m_upvals_n;
    nl_LuaFuncBlock_t *m_func;
    // void *env;
    // nl_UpVal_t **upvals;
} nl_LuaFunction_t;

typedef struct {
    int m_type; // LUA_TNIL, LUA_TBOOLEAN, LUA_TNUMBER, LUA_TSTRING
    union {
        int b;
        nl_LuaNumber_t num;
        nl_String_t str;
		nl_LuaFunction_t *func;
		void *p;
    } m_val;
} nl_LuaValue_t;

typedef struct {
    nl_String_t m_name;
    nl_Integer_t m_startpc;
	nl_Integer_t m_endpc;
} nl_LuaLocalVar_t;

typedef struct {
    int m_stackfunc;
    int m_stackbase;
    int m_stacktop;
    int *m_savedpc;
    int m_results_n;
} nl_LuaCallInfo_t;

/* LUA VM */

typedef struct {
	nl_LuaValue_t m_stack[NL_LUA_MAXSTACK];
	int m_stacktop;
	nl_LuaCallInfo_t m_frames[NL_LUA_MAXFRAMES];
	nl_LuaCallInfo_t *m_current;
} nl_LuaVMState_t;

typedef struct {
	int m_magic;
	unsigned char m_version;
	unsigned char m_format;
	unsigned char m_endianness;
	unsigned char m_int_s;
	unsigned char m_size_s;
	unsigned char m_inst_s;
	unsigned char m_luanum_s;
	unsigned char m_integral_f;
} nl_LuaBinHeader_t;

struct nl_LuaFuncBlock_t {
	nl_String_t m_source;
	nl_Integer_t m_linedef;
	nl_Integer_t m_lastlinedef;
	unsigned char m_upval_n;
	unsigned char m_param_n;
	unsigned char m_vararg_f;
	unsigned char m_stack_s;
	nl_List_t m_inst;
	nl_List_t m_const;
	nl_List_t m_funcs;
	
	nl_List_t m_lines;
	nl_List_t m_locals;
	nl_List_t m_upvals;
};

/* LUA VM FUNCTIONS */

int nl_loadbin(char *bin, int len);

#endif /* NANOLUA_H */


#ifdef NANOLUA_IMPL

#include "nostd_utils.h"
#include <stdio.h>
#include <stdlib.h>

/* STRING FUNCTIONS */

nl_String_t nl_str_new(char *data, int len) {
	nl_String_t str;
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
	nl_Bytestream_t *stream = malloc(sizeof(nl_Bytestream_t));  // TODO: custom malloc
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
	
	printf("src len: %d, src name:\n", funcblock.m_source.m_len);
	for (int i = 0; i < funcblock.m_source.m_len; i++) {
		printf("%c", funcblock.m_source.m_data[i]);
	}
	printf("\n");
	
	printf("inst len: %d, inst list:\n", funcblock.m_inst.m_size);
	for (int i = 0; i < funcblock.m_inst.m_size; i++) {
		printf("%d\n", *((int*)(nl_list_get(&(funcblock.m_inst), i))));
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
	
	printf("lines len: %d, lines list:\n", funcblock.m_lines.m_size);
	for (int i = 0; i < funcblock.m_lines.m_size; i++) {
		printf("%d\n", *((nl_Integer_t*)(nl_list_get(&(funcblock.m_lines), i))));
	}
	printf("\n");
	
	printf("locals len: %d, locals list:\n", funcblock.m_locals.m_size);
	for (int i = 0; i < funcblock.m_locals.m_size; i++) {
		nl_LuaLocalVar_t locvar = *((nl_LuaLocalVar_t*)(nl_list_get(&(funcblock.m_locals), i)));
		for (int j = 0; j < locvar.m_name.m_len; j++) {
			printf("%c", locvar.m_name.m_data[j]);
		}
		printf(" %d %d\n", locvar.m_startpc, locvar.m_endpc);
	}
	printf("\n");
	
	printf("upvals len: %d, upvals list:\n", funcblock.m_upvals.m_size);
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

nl_LuaValue_t nl_get_regconst(nl_LuaValue_t *stackbase, nl_LuaFuncBlock_t *func, int regconst) {
    if (regconst & 0x100) {
        int const_idx = regconst & 0xFF;
        return *(nl_LuaValue_t *)(func->m_const.m_data + const_idx * func->m_const.m_elemsize);
    }
    return stackbase[regconst];
}

void nl_vm_execute(nl_LuaVMState_t *vmstate) {
    nl_LuaCallInfo_t *callinfo = vmstate->m_current;
    nl_LuaFunction_t *func = vmstate->m_stack[callinfo->m_stackfunc].m_val.func;
    nl_LuaValue_t *stackbase = &vmstate->m_stack[callinfo->m_stackbase];
    int *pc = callinfo->m_savedpc;

    while (1) {
        int i = *pc++;
        int op = NL_LUA_GET_OPCODE(i);
        int a = NL_LUA_GETARG_A(i);

        switch (op) {
			
			case OP_MOVE: {
				int b = NL_LUA_GETARG_B(i);
				stackbase[a] = stackbase[b];
				break;
			}
				
			case OP_LOADK: {
				int bx = NL_LUA_GETARG_Bx(i);
				stackbase[a] = *((nl_LuaValue_t*)nl_list_get(&(func->m_func->m_const), bx));
				break;
			}
				
			case OP_ADD: {
				nl_LuaValue_t regb = nl_get_regconst(stackbase, func->m_func, NL_LUA_GETARG_B(i));
				nl_LuaValue_t regc = nl_get_regconst(stackbase, func->m_func, NL_LUA_GETARG_C(i));
				stackbase[a].m_type = NL_LUA_TNUMBER;
				stackbase[a].m_val.num = regb.m_val.num + regc.m_val.num;
				break;
			}
			
			case OP_CLOSURE: {
				int bx = NL_LUA_GETARG_Bx(i);
				nl_LuaFuncBlock_t *child_func = (nl_LuaFuncBlock_t*)nl_list_get(&(func->m_func->m_funcs), bx);

				nl_LuaFunction_t *new_func = (nl_LuaFunction_t *)malloc(sizeof(nl_LuaFunction_t)); // TODO: custom malloc
				new_func->m_isc = 0;
				new_func->m_upvals_n = (unsigned char)child_func->m_upval_n;
				new_func->m_func = child_func;

				stackbase[a].m_type = NL_LUA_TFUNCTION;
				stackbase[a].m_val.func = new_func;
				break;
			}
			
			case OP_CALL: {
				int b = NL_LUA_GETARG_B(i);
				int c = NL_LUA_GETARG_C(i);
				int args_n = (b == 0) ? (vmstate->m_stacktop - (callinfo->m_stackbase + a + 1)) : (b - 1);

				callinfo->m_savedpc = pc;

				nl_LuaFunction_t *callee = stackbase[a].m_val.func;

				nl_LuaCallInfo_t *new_callinfo = ++vmstate->m_current;
				new_callinfo->m_stackfunc = callinfo->m_stackbase + a;
				new_callinfo->m_stackbase = new_callinfo->m_stackfunc + 1;
				new_callinfo->m_stacktop = new_callinfo->m_stackbase + callee->m_func->m_stack_s;
				new_callinfo->m_savedpc = (int*)callee->m_func->m_inst.m_data;
				new_callinfo->m_results_n = c - 1;

				for (int r = args_n; r < callee->m_func->m_stack_s; r++) {
					vmstate->m_stack[new_callinfo->m_stackbase + r].m_type = NL_LUA_TNIL;
				}
				vmstate->m_stacktop = new_callinfo->m_stacktop;
				
				callinfo = new_callinfo;
				func = callee;
				stackbase = &vmstate->m_stack[callinfo->m_stackbase];
				pc = callinfo->m_savedpc;
				break;
			}
			
			case OP_RETURN: {
				int b = NL_LUA_GETARG_B(i);
				int ret_n = (b == 0) ? (vmstate->m_stacktop - (callinfo->m_stackbase + a)) : (b - 1);
				int wanted_ret_n = callinfo->m_results_n;
				int func_idx = callinfo->m_stackfunc;

				if (wanted_ret_n == -1) { // MULTRET
					for (int r = 0; r < ret_n; r++) {
						vmstate->m_stack[func_idx + r] = stackbase[a + r];
					}
					vmstate->m_stacktop = func_idx + ret_n;
				} else {
					for (int r = 0; r < wanted_ret_n; r++) {
						if (r < ret_n) {
							vmstate->m_stack[func_idx + r] = stackbase[a + r];
						} else {
							vmstate->m_stack[func_idx + r].m_type = NL_LUA_TNIL;
						}
					}
				}

				if (callinfo == &vmstate->m_frames[0]) {
					return;
				}

				callinfo = --vmstate->m_current;
				func = vmstate->m_stack[callinfo->m_stackfunc].m_val.func;
				stackbase = &vmstate->m_stack[callinfo->m_stackbase];
				pc = callinfo->m_savedpc;
				if (wanted_ret_n != -1) {
					vmstate->m_stacktop = callinfo->m_stacktop;
				}
				break;
			}

            default: {
                printf("unknown opcode: %d\n", op);
                return;
			}
        }
    }
}

void nl_state_init(nl_LuaVMState_t *vmstate) {
    for (int i = 0; i < NL_LUA_MAXSTACK; i++) {
        vmstate->m_stack[i].m_type = NL_LUA_TNIL;
    }
    vmstate->m_stacktop = 0;
    vmstate->m_current = NULL;
}

void nl_load_main(nl_LuaVMState_t *vmstate, nl_LuaFuncBlock_t *mainfunc) {
    nl_LuaFunction_t *func = (nl_LuaFunction_t *)malloc(sizeof(nl_LuaFunction_t)); // TODO: custom malloc
    func->m_isc = 0;
    func->m_upvals_n = (unsigned char)mainfunc->m_upval_n;
    func->m_func = mainfunc;

    vmstate->m_stack[0].m_type = NL_LUA_TFUNCTION;
    vmstate->m_stack[0].m_val.func = func;

    nl_LuaCallInfo_t *callinfo = &vmstate->m_frames[0];
    vmstate->m_current = callinfo;
    callinfo->m_stackfunc = 0;
    callinfo->m_stackbase = 1;
    callinfo->m_stacktop = callinfo->m_stackbase + mainfunc->m_stack_s;
    callinfo->m_savedpc = (int*)mainfunc->m_inst.m_data;
    callinfo->m_results_n = 1; // should be 0

    vmstate->m_stacktop = callinfo->m_stacktop;
}

int nl_loadbin(char *bin, int len) {
	nl_Bytestream_t *stream;
	stream = nl_bs_init(bin, len);
	
	nl_LuaBinHeader_t header;
	nl_bs_parse(stream, &header, sizeof(nl_LuaBinHeader_t));

	printf("%02X %02X %02X %02X %02X %02X %02X %02X %02X\n", header.m_magic, header.m_version, header.m_format, header.m_endianness, header.m_int_s, header.m_size_s, header.m_inst_s, header.m_luanum_s, header.m_integral_f);

	nl_LuaFuncBlock_t mainfunc = nl_parsefunc(stream);
	
	nl_LuaVMState_t vmstate;
	nl_state_init(&vmstate);
	nl_load_main(&vmstate, &mainfunc);
	nl_vm_execute(&vmstate);
	
	nl_LuaValue_t result = vmstate.m_stack[0];
	if (result.m_type == NL_LUA_TNUMBER) {
		printf("script result: %f\n", result.m_val.num);
	} else {
		printf("wrong return type: %d\n", result.m_type);
	}

	return 0;
}

#undef NANOLUA_IMPL
#endif /* NANOLUA_IMPL */

