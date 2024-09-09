#include <assert.h>
#include <fcntl.h> 
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "tests/syscall_mock.h"
#include "builtin.h"
#include "command.h"
#include "execute.h"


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
            int ret_dup2=dup2(fd_out, STDOUT_FILENO);
            if(ret_dup2==-1){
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
        argv = free_array(argv, argc);
        exit(EXIT_FAILURE);
    }
    argv = free_array(argv, argc);
}

void execute_pipeline(pipeline apipe){
    assert (apipe != NULL );  // chequeo de la precondicion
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
                if(pipeline_length(apipe) > 1){
                    if(pipe(pipefd) == -1){
                        perror("Pipe error.\n");
                        exit(EXIT_FAILURE);
                    }
                }
                pid_t fork_return = fork();
                if(fork_return == -1){                         // error en el fork.
                    perror("Fork error.\n");
                    exit(EXIT_FAILURE);
                } else if(fork_return == 0){                   //estoy en el hijo.
                    if(prev_input != 0){
                        int ret_dup2=dup2(prev_input, STDIN_FILENO);        //se redirige stdin para que lea desde prev_input.
                        if(ret_dup2==-1){
                            perror("dup2");
                            exit(EXIT_FAILURE);
                        }
                    }
                    if(pipeline_length(apipe) > 1){
                        int ret_dup2=dup2(pipefd[1], STDOUT_FILENO);        //si resta algun un comando se redirige el stdout actual al fd de salida.
                        if(ret_dup2==-1){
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