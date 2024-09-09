#include <assert.h>
#include <fcntl.h> 
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "builtin.h"
#include "command.h"
#include "execute.h"
#include "string.h"
#include "tests/syscalls_mock.h"



static char** scommand_to_arg (scommand cmd) { //Transforma los comandos en una lista de argumentos para que luego el execvp ejecute
    assert (cmd != NULL) ;
    unsigned int length_cmd = scommand_length(cmd) ;
    char **argv = calloc(sizeof(char*), length_cmd + 1 ) ;
    if (argv != NULL){

        for (unsigned int i = 0u ; i < length_cmd ; i++) {
            char * arg = strdup(scommand_front (cmd)) ; // va tomando por parte al comando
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

static char **free_array(char *argv[], unsigned int argc){
    for(unsigned int i = 0; i < argc; i++){
        free(argv[i]);
    }
    free(argv);
    argv = NULL;
    return argv;
}

static void execute_scommand (scommand cmd){
        assert (cmd!=NULL ) ; //chequeamos que el comando no sea vacio
    char *redir_in = scommand_get_redir_in(cmd);
    char *redir_out = scommand_get_redir_out(cmd);

    if(redir_in != NULL){
        int fd_in = open(redir_in, O_RDONLY, S_IRWXU);
        if(fd_in == -1){
            perror("Archivo de entrada invalido.\n");
            exit(EXIT_FAILURE);
        } else{
            int ret_dup=dup2(fd_in, STDIN_FILENO);
            if(ret_dup==-1){
                perror("dup2");
                exit(EXIT_FAILURE);
            }
            int ret_close=close(fd_in);
            if(ret_close==-1){
                perror("close");
                exit(EXIT_FAILURE);
            }
        }
    }
    if(redir_out != NULL){
        int fd_out = open(redir_out, O_WRONLY | O_CREAT, S_IRWXU);
        if(fd_out == -1){
            perror("Archivo de salida invalido.\n");
            exit(EXIT_FAILURE);
        } else{
            int ret_dup=dup2(fd_out, STDOUT_FILENO);
                if(ret_dup==-1){
                perror("dup2");
                exit(EXIT_FAILURE);
            }
            int ret_close=close(fd_out);
            if(ret_close==-1){
                perror("close");
                exit(EXIT_FAILURE);
            }
        }
    }
    unsigned int argc = scommand_length(cmd);
    char **argv = scommand_to_arg (cmd);
    if(execvp(argv[0], argv) == -1){
        perror("No existe el comando.\n");
        exit(EXIT_FAILURE);
    }
    argv = free_array(argv, argc);
}

/*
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
*/



void execute_pipeline(pipeline apipe){
    assert (apipe != NULL );  // chequeo de la precondicion
    /*
    int length_pipe = pipeline_length (apipe) ;
    if (pipeline_is_empty(apipe)) {
        int pid = fork () ; 
        if (pid == 0) { 
            exit(EXIT_SUCCESS) ;
        } 
    }
    */
    if (!pipeline_is_empty(apipe)){
        scommand cmd = pipeline_front(apipe);
        if(builtin_is_internal(cmd)){
            builtin_run(cmd);
        } else{
            unsigned int length = pipeline_length(apipe);
            int pipefd[2];
            pipefd[0] = 0;
            pipefd[1] = 1;
            while(!pipeline_is_empty(apipe)){                   //mientras el pipeline tenga algo itero.
                int prev_input = pipefd[0];
                pid_t fork_return = fork();
                if(fork_return == -1){                         // error en el fork.
                    perror("Fork error.\n");
                    exit(EXIT_FAILURE);
                } else if(fork_return == 0){                   //estoy en el hijo.
                    if(prev_input != 0){
                        int ret_dup=dup2(prev_input, STDIN_FILENO);        //se redirige stdin para que lea desde prev_input.
                        if(ret_dup==-1){
                            perror("dup2");
                            exit(EXIT_FAILURE);
                        }
                    }
                    if(pipeline_length(apipe) > 1){
                        int ret_dup=dup2(pipefd[1], STDOUT_FILENO);        //si resta algun un comando se redirige el stdout actual al fd de salida.
                        if(ret_dup==-1){
                            perror("dup2");
                            exit(EXIT_FAILURE);
                        }
                    }
                    if(pipefd[0] != 0){
                        int ret_close=close(pipefd[0]);
                        if(ret_close==-1){
                        perror("close");
                        exit(EXIT_FAILURE);
                        }
                        pipefd[0] = 0;
                    }                                         // se "reinician" los file descriptors
                    if(pipefd[1] != 1){
                        int ret_close=close(pipefd[1]);
                        if(ret_close==-1){
                        perror("close");
                        exit(EXIT_FAILURE);
                        }
                        pipefd[1] = 1;
                    }
                    execute_scommand(pipeline_front(apipe));
                } else {                                       //estoy en el padre.
                    if(prev_input != 0){
                        int ret_close=close(prev_input);
                        if(ret_close==-1){
                        perror("close");
                        exit(EXIT_FAILURE);
                        }
                        prev_input = 0;
                    }                                         // se "reinician" los file descriptors
                    if(pipefd[1] != 1){
                        int ret_close=close(pipefd[1]);
                        if(ret_close==-1){
                        perror("close");
                        exit(EXIT_FAILURE);
                        }
                        pipefd[1] = 1;
                    }
                    pipeline_pop_front(apipe);
                }
            }
            if(pipeline_get_wait(apipe)){                       //comprueba si se debe esperar a que todos los procesos hijos terminen.
                for(unsigned int i = 0; i < length; i++){
                    wait(NULL);
                }
            }
        }
    }
}
 
        
        
        /* pipeline_pop_front (apipe) ; 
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


}*/
