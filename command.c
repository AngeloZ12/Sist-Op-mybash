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
    gpointer head = g_slist_nth(self->cmdargs, 0);
    self->cmdargs = g_list_remove(self->cmdargs, head);
    free(head);
}
//   



struct pipeline{ //([scommand], bool) ej: "xeyes &"" == ( [(["xeyes"],NULL,NULL)], false )

    GSList *scommand;
    bool plain; // foreground background (si tiene & o no)
};







