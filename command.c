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
    char *dir_entrada;
    char *dir_salida;
};

scommand scommand_new(void){
    scommand result = malloc (sizeof (struct scommand_s)); 
    assert (result != NULL); 
    result->cmdargs = NULL;
    result->dir_entrada = NULL;
    result->dir_salida = NULL;
    assert(result != NULL && scommand_is_empty (result) && scommand_get_redir_in (result) == NULL && scommand_get_redir_out (result) == NULL) ;
    return result;
}

scommand scommand_destroy(scommand self){
    assert(self!=NULL);
    g_slist_free_full(self->cmdargs,(GDestroyNotify)*free);
    free(self->dir_entrada);
    self->dir_entrada = NULL;
    free(self->dir_salida);
    self->dir_salida=NULL;
    free(self);
    self = NULL;
    
    assert(self==NULL);
}

struct pipeline{ //([scommand], bool) ej: "xeyes &"" == ( [(["xeyes"],NULL,NULL)], false )

    GSList *scommand;
    bool plano; // foreground background (si tiene & o no)
};







