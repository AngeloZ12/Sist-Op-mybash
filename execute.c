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
            char * arg = scommand_front (cmd) ; // va tomando por parte al comando
            scommand_pop_front (cmd) ;  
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
    assert (apipe != NULL ) ; 
    int length_pipe = pipeline_length (apipe) ;
    if (pipeline_is_empty(apipe)) {
        int pid = fork () ; 
        if (pid == 0) { 
            exit(EXIT_SUCCESS) ;
        } 
    }
    
    
    else if (!pipeline_is_empty(apipe)) {
        scommand cmd = pipeline_front (apipe) ;
        pipeline_pop_front (apipe) ; 
        int n = scommand_length (cmd) ;  
        if (length_pipe == 1 ) {
            if (builtin_is_internal(cmd)) {
                execute_scommand (cmd) ; 
                scommand_destroy (cmd) ;  
                exit(EXIT_SUCCESS) ; 
            }
            int pid = fork () ;
            if (pid == 0) {
                execute_scommand (cmd) ; 
                scommand_destroy (cmd) ; 
                exit (EXIT_SUCCESS) ; 
            } 
            else if (pid != 0 ) {
                wait (NULL) ; 
                exit(EXIT_SUCCESS) ; 
            }
        else if (length_pipe == 2) {
            int pipefd1[2] ; //pipes que conectan los child process (comandos)
            pipe (pipefd1) ;
            int fork_return1 = fork () ; //ls -la | wc 
            if (fork_return1 == -1) {
                perror ("Error forking \n") ; 
                exit (EXIT_FAILURE) ; 
            }
            else if (fork_return1 == 0 ) { //estoy en el primer nene
                close (pipefd1 [0]) ; 
                dup2 (pipefd1[1], STDOUT_FILENO) ; 
                close (pipefd1[1]) ; 
                execute_scommand (cmd) ; 
                scommand_destroy (cmd) ; 
                exit (EXIT_SUCCESS) ; 

            } 
            else if (fork_return1 != 0) {
                int fork_return2 = fork() ; 
                if (fork_return2 == -1 ) {
                    perror ("Error forking segundo hijo \n") ; 
                    exit (EXIT_FAILURE) ;
                }
                if (fork_return2==0) { // estoy en el segundo nene
                    close (pipefd1[1]); //cerramos porque no vamos a escribir nada en este pipe 
                    dup2 (pipefd1[0],STDIN_FILENO) ; 
                    close (pipefd1[0]) ; //cerramos porque esta duplicado 
                    scommand cmd2 = pipeline_front (apipe) ; 
                    execute_scommand (cmd2) ; 
                    scommand_destroy (cmd2) ; 



                }
                close (pipefd1[0]) ; 
                close (pipefd1[1]) ; 
                waitpid (fork_return1, NULL, 0) ;
                waitpid (fork_return2, NULL, 0 ) ; 
                exit(EXIT_SUCCESS) ; 
 
            }

        }     
        }


}
}

