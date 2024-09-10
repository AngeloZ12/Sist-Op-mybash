#include <assert.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <glib.h>
#include "command.h" 
#include "strextra.h"



struct scommand_s { //([char*],char*,char*)
    GSList *cmdargs;  
    char *dir_in;
    char *dir_out;
};

scommand scommand_new(void){
    scommand result = malloc (sizeof (struct scommand_s)); 
    assert (result != NULL); 
    result->cmdargs = NULL;
    result->dir_in = NULL;
    result->dir_out = NULL;
    assert(result != NULL && scommand_is_empty (result) && scommand_get_redir_in (result) == NULL && scommand_get_redir_out (result) == NULL) ;
    return result;
}

scommand scommand_destroy(scommand self){
    assert(self!=NULL);
    g_slist_free_full(self->cmdargs,(GDestroyNotify)*free);
    free(self->dir_in);
    self->dir_in = NULL;
    free(self->dir_out);
    self->dir_out=NULL;
    free(self);
    self = NULL;
    assert(self==NULL);
    return self;
}

void scommand_push_back(scommand self, char * argument) {
    assert(self!=NULL && argument != NULL);
    self->cmdargs = g_slist_append(self->cmdargs, argument);
    assert(!scommand_is_empty(self));
}

void scommand_pop_front(scommand self){
    assert(self!=NULL && !scommand_is_empty(self));
    gpointer head = g_slist_nth_data(self->cmdargs, 0);
    self->cmdargs = g_slist_remove(self->cmdargs, head);
    free(head);
}

void scommand_set_redir_in(scommand self, char * filename){
    assert(self!=NULL);
    free(self->dir_in);
    self->dir_in = filename;
}


void scommand_set_redir_out(scommand self, char * filename){
    assert(self!=NULL);
    free(self->dir_out);
    self->dir_out = filename;
}

bool scommand_is_empty(const scommand self){
    assert(self!=NULL);
    return (self->cmdargs == NULL);
}

unsigned int scommand_length(const scommand self){
    assert(self!=NULL);
    unsigned int length = g_slist_length(self->cmdargs);
    assert((length==0) == scommand_is_empty(self));
    return length;
}

char * scommand_front(const scommand self){
    assert(self!=NULL && !scommand_is_empty(self));
    char * first = g_slist_nth_data(self->cmdargs, 0);
    assert(first!=NULL);
    return first;
}

char * scommand_get_redir_in(const scommand self){
    assert(self!=NULL);
    return (self->dir_in);
    
}

char * scommand_get_redir_out(const scommand self){
    assert(self!=NULL);
    return (self->dir_out); 
}

char * str_merge_free(char *s1, char *s2){
    char *b = strmerge(s1, s2);
    free(s1);
    s1 =  NULL;
    return b;
}

char * scommand_to_string(const scommand self){
    assert(self != NULL);

    GSList* list = self->cmdargs; // son los comandos
    char* result = strdup(""); // result va a ser toda la cadena de caracteres

    if (list != NULL) { // si hay comandos =>
        result = str_merge_free(result, list->data);                      //SI HAY FALLA DE MEMORIA REVISAR ESTO************
        list = g_slist_next(list);
        while (list != NULL) {
            result = str_merge_free(result, " ");
            result = str_merge_free(result, list->data); // 
            list = g_slist_next(list);
        }
    }

    if (self->dir_out != NULL) {
        result = str_merge_free(result, " > ");
        result = str_merge_free(result, self->dir_out);
    }

    if (self->dir_in != NULL) {
        result = str_merge_free(result, " < ");
        result = str_merge_free(result, self->dir_in);
    }

    // Notar que todo el manejo de errores pasa por str_concat

    assert(scommand_is_empty(self) || 
    scommand_get_redir_in(self) == NULL || 
    scommand_get_redir_out(self) == NULL || 
    strlen(result) > 0u);

    return (result);
}

//-----------pipeline-------------


struct pipeline_s{ //([scommand], bool) ej: "xeyes &"" == ( [(["xeyes"],NULL,NULL)], false )
    GSList *scmd;
    bool ground; // foreground background (si tiene & o no)
};

pipeline pipeline_new(void){
    pipeline result = malloc(sizeof (struct pipeline_s)); 
    result->scmd = NULL;
    result->ground = TRUE;
    assert(result != NULL && pipeline_is_empty(result) && pipeline_get_wait(result));
    return result;
}

pipeline pipeline_destroy(pipeline self){
    assert(self!=NULL);
    for(unsigned int i = 0u; i < pipeline_length(self); i++){
        scommand_destroy(g_slist_nth_data(self->scmd, i));
    }
    g_slist_free(self->scmd);
    self->scmd= NULL;
    free(self);
    self = NULL;
    assert(self == NULL);
    return self;
}


void pipeline_push_back(pipeline self, scommand sc){
    assert (self != NULL && sc != NULL);
    self->scmd = g_slist_append(self->scmd, sc);
    assert (!pipeline_is_empty(self)); 
}


void pipeline_pop_front(pipeline self){
    assert(self!=NULL && !pipeline_is_empty(self)) ;
    gpointer head = g_slist_nth_data(self->scmd, 0);
    self->scmd = g_slist_remove(self->scmd, head);
    free(head);
}

void pipeline_set_wait(pipeline self, const bool w){
    assert(self!=NULL);
    self->ground = w;
}

bool pipeline_is_empty(const pipeline self){
    assert(self!=NULL);
    return self->scmd == NULL;
}

unsigned int pipeline_length(const pipeline self){
    assert(self!=NULL);
    unsigned int length = g_slist_length(self->scmd);
    assert((length == 0) == pipeline_is_empty(self));
    return length;
}


scommand pipeline_front(const pipeline self){
    assert(self!=NULL && !pipeline_is_empty(self));
    scommand first = g_slist_nth_data(self->scmd, 0); 
    assert(first!=NULL);
    return first;
}


bool pipeline_get_wait(const pipeline self){
    assert(self != NULL);
    return self->ground;
}

char * pipeline_to_string(const pipeline self){
    assert(self != NULL);
    char* result = strdup(""); 
    GSList *list = self->scmd;
    if(list!=NULL){
        char * str =  scommand_to_string(list->data);
        result = str_merge_free(result, str);
        free(str);
        str = NULL;
        list=g_slist_next(list);

        while(list!=NULL){
            result = str_merge_free(result, " | ");
            str =  scommand_to_string(list->data);
            result = str_merge_free(result, str);
            free(str);
            str = NULL;
            list = g_slist_next(list);
        }
        if(!pipeline_get_wait(self)){
            result=str_merge_free(result, " & ");
        }
    }
    assert(pipeline_is_empty(self) || pipeline_get_wait(self) || strlen(result)>0);
    return result;
}