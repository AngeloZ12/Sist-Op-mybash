#include "builtin.h"
#include <stdbool.h>
#include "command.h"
#include "parsing.h"
#include <stdlib.h>

static bool is_cd(scommand cmd){
    char* is_internal = NULL;
	is_internal = scommand_to_string(cmd);
	bool internal = false;
    return (&is_internal == "cd");
}


static bool is_help(scommand cmd){
    char* is_internal = NULL;
	is_internal = scommand_to_string(cmd);
	bool internal = false;
    return (&is_internal == "help");
}

static bool is_exit(scommand cmd){
    char* is_internal = NULL;
	is_internal = scommand_to_string(cmd);
	bool internal = false;
    return (&is_internal == "exit");
}

bool builtin_is_internal(scommand cmd){
	assert (cmd != NULL);
	bool internal = false;
	
	if (is_help(cmd)){
	
		internal = true;

	}
    else if (is_cd(cmd)){
	
		internal = true;
		
	}
    else if (is_exit(cmd)){
	
		internal = true;
		
	}
	
	return internal;
}




bool builtin_alone(pipeline p){
    assert(p != NULL);
    return ((pipeline_length(p) == 1) && builtin_is_internal(pipeline_front(p)));
}

void builtin_run(scommand cmd){
    assert (builtin_is_internal(cmd));
    if(is_help(cmd)){
        printf( "MyBash by 'Los Pibes Mate'\n"
                "Integrantes:\n"
                "-Maccioni Luca\n"
                "-Melo Agustín\n"
                "-Rimada Valentino\n"
                "-Zoppetti Angelo\n"
                "Cd: Cambia entre directorios.\n"
                "Help: Imprime por pantalla un mensaje de ayuda.\	n"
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
            chdir(getenv("HOME"));
        } 
        else {
            scommand_pop_front(cmd);
		    chdir(scommand_front(cmd));
	    }
    }
}

