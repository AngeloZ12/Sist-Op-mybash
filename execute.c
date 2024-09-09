#include <assert.h>
#include <fcntl.h> 
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "builtin.h"
#include "command.h"
#include "execute.h"


static char** scommand_to_arg (scommand cmd) { //Transforma los comandos en una lista de argumentos para que luego el execvp ejecute
    assert (cmd != NULL) ;
    unsigned int length_cmd = scommand_length(cmd) ;
    char **argv = calloc(sizeof(char*), length_cmd + 1 ) ;
    if (argv != NULL){

        for (unsigned int i = 0u ; i < length_cmd ; i++) {
            char * arg = scommand_to_string (cmd) ; // va tomando por parte al comando 
            argv[i]= arg ;

        }
        argv[length_cmd] = NULL ; // el ultimo puntero de la lista siempre es null 
        
    }

    if(argv==NULL){
        perror("Fallo el calloc");
        exit(EXIT_FAILURE);
    }
    return argv ;     
}


static void execute_scommand (scommand cmd) {
    assert (cmd!=NULL ) ; //chequeamos que el comando no sea vacio
    if (!scommand_is_empty(cmd) && builtin_is_internal(cmd)) { // si es built in se ejecuta y luego exiteamos 
        builtin_run (cmd) ;
        exit (EXIT_SUCCESS) ;         
    }
    else if (!scommand_is_empty(cmd)) { //en este caso no es built in sino que un comando externo
        char **argv = scommand_to_arg (cmd) ; 
        execvp(argv[0], argv) ; //argv[0] = puntero al string de la cadena (programa) a ejecutar y luego le siguen sus argumentos

        printf ("Hubo un error al ejecutar\n") ; // en caso de que no se ejecute el comando salta el error ya que ahi retorne el execvp
        exit(EXIT_FAILURE) ;

    }
    else { //seria como hacer un enter con nada 
        exit(EXIT_SUCCESS) ;
    }

    printf ("Hubo un error al ejectutar\n") ; //No deberia llegar aca nunca 
    exit (EXIT_FAILURE) ; 
}

void execute_pipeline(pipeline apipe){

};

