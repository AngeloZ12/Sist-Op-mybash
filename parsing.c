#include <stdlib.h>
#include <stdbool.h>

#include "parsing.h"
#include "parser.h"
#include "command.h"

static scommand parse_scommand(Parser p) {
    /* Devuelve NULL cuando hay un error de parseo */
    parser_skip_blanks(p);
    bool is_pipe = false;
    bool is_background = false;
    parser_op_pipe(p, &is_pipe);
    parser_op_background(p , &is_background);
    
    if(is_pipe){
    	printf("Sintaxis error (|)\n"); //Chequeo si no hay un | al arrancar
    	return NULL;                    // un comando simple 
    }
    else if(is_background){
    	printf("Sintaxis error (&)\n"); //Chequeo si no hay un & al arrancar
    	return NULL;	               // un comando simple
    }

//--------------------------------------------------------------------
    scommand scmd = scommand_new();	
    char* arg = NULL;
	arg_kind_t type;
    
    while(!parser_at_eof(p)){
    
    parser_skip_blanks(p);
    arg = parser_next_argument(p , &type);
    
    //Encontro un | o \n
    if(arg == NULL){
    	break;                            
    }
    //Chequea si es un comando
    if(type == ARG_NORMAL){               
    	scommand_push_back(scmd , arg);
    }
    //Chequea si es un INPUT
    if(type == ARG_INPUT && scommand_get_redir_in(scmd) == NULL){
    	scommand_set_redir_in(scmd , arg);  
    }
    //Chequea que no sean dos INPUTS
    else if (type == ARG_INPUT && scommand_get_redir_in(scmd) != NULL){
    	scmd = scommand_destroy(scmd);		
    	break;
    }
    //Chequea si es un OUTPUT
    if(type == ARG_INPUT && scommand_get_redir_out(scmd) == NULL){
    	scommand_set_redir_out(scmd , arg);
    }
    //Chequea que no sean dos OUTPUTS
    else if (type == ARG_INPUT && scommand_get_redir_in(scmd) != NULL){
    	scmd = scommand_destroy(scmd);	   
    	break;
    }
    
    return scmd;
}

pipeline parse_pipeline(Parser p) {
    pipeline result = pipeline_new();
    scommand cmd = NULL;
    bool error = false, another_pipe=true;

    cmd = parse_scommand(p);
    error = (cmd==NULL); /* Comando inválido al empezar */
    if(error && )
    while (another_pipe && !error) {
        /*
         * COMPLETAR
         *
         */
    }
    /* Opcionalmente un OP_BACKGROUND al final */
    }
    /*
     *
     * COMPLETAR
     *
     */

    /* Tolerancia a espacios posteriores */
    /* Consumir todo lo que hay inclusive el \n */
    /* Si hubo error, hacemos cleanup */

    return NULL; // MODIFICAR
}

