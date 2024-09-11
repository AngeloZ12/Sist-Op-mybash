#include "builtin.h"
#include "command.h"
#include "parsing.h"
#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>
#include "tests/syscall_mock.h"

static bool is_cd(scommand cmd){
	return ((strcmp("cd", scommand_front(cmd)) == 0));
}

static bool is_help(scommand cmd){
	return ((strcmp("help", scommand_front(cmd)) == 0));
}

static bool is_exit(scommand cmd){
	return ((strcmp("exit", scommand_front(cmd)) == 0));
}

bool builtin_is_internal(scommand cmd){
	assert (cmd != NULL);
	return (is_cd(cmd) || is_help(cmd) || is_exit(cmd));
}

bool builtin_alone(pipeline p){
    assert(p != NULL);
    return ((pipeline_length(p) == 1) && builtin_is_internal(pipeline_front(p)));
}

void builtin_run(scommand cmd){
    assert (builtin_is_internal(cmd));
    int ret_cd;
    if(is_help(cmd)){
        printf( "MyBash by 'Los Pibes Mate'\n"
                "Integrantes:\n"
                "-Maccioni Luca\n"
                "-Melo Agustin\n"
                "-Rimada Valentino\n"
                "-Zoppetti Angelo\n"
                "Funciones:\n"
                "Cd: Cambia entre directorios.\n"
                "Help: Imprime por pantalla un mensaje de ayuda.\n"
                "Exit: Cierra el programa.\n");
    }

    else if(is_exit(cmd)){
        printf("Gracias por utilizar nuestro Bash!!\n");
        exit(EXIT_SUCCESS);
    }
    
    else if(is_cd(cmd)){
        if(scommand_length(cmd)>2){
        printf("Demasiados argumentos\n");
		}
        else if(scommand_length(cmd) == 1){
            ret_cd=chdir(getenv("HOME"));
        } 
        else {
            scommand_pop_front(cmd);
		    ret_cd=chdir(scommand_front(cmd));
	    }

        if(ret_cd==-1){
            perror("cd:");
        }
    }
}

