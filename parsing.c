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
    //Chequea si es un INPUT y lo setea
    if(type == ARG_INPUT && scommand_get_redir_in(scmd) == NULL){
    	scommand_set_redir_in(scmd , arg);  
    }
    //Chequea que no sean dos INPUTS 
    else if (type == ARG_INPUT && scommand_get_redir_in(scmd) != NULL){
    	scmd = scommand_destroy(scmd);		
    	break;
    }
    //Chequea si es un OUTPUT y lo setea
    if(type == ARG_OUTPUT && scommand_get_redir_out(scmd) == NULL){
    	scommand_set_redir_out(scmd , arg);
    }
    //Chequea que no sean dos OUTPUTS
    else if (type == ARG_OUTPUT && scommand_get_redir_in(scmd) != NULL){
    	scmd = scommand_destroy(scmd);	   
    	break;
    }
    
    }
    return scmd;
}


pipeline parse_pipeline(Parser p) {
	pipeline result = NULL;
    scommand cmd = NULL;
    bool error = false, another_pipe=true;

	/* Comando inválido al empezar */
    cmd = parse_scommand(p);
    error = (cmd==NULL); 
    if(!error &&  scommand_is_empty(cmd)){
    	return NULL;
    }
    result = pipeline_new();
    //Arranque del parseo
    while (another_pipe && !error) {
        //Agrego al resultado el comando
        pipeline_push_back(result , cmd); 
        // Me fijo si hay mas cosas o si termino
        parser_op_pipe(p , &another_pipe);
        
        if(another_pipe){
        	//Cargo el siguiente comando
        	cmd = parse_scommand(p);   
        	//Reviso que no tenga errores
        	error = (cmd==NULL);      
        }
        
    }
    /* Si hubo error, hacemos cleanup */
	if(error){
		result = pipeline_destroy(result);
		printf("Error al ingreso del comando\n");
		return NULL;
	}
	else if (!error && p != NULL && !parser_at_eof(p)){
		parser_skip_blanks(p);
		/* Opcionalmente un OP_BACKGROUND al final */
		bool background = false;
		parser_op_background(p , &background);
		pipeline_set_wait(result , !background);
	}
    
    /* Consumir todo lo que hay inclusive el \n */
    bool garbage = false;
    parser_garbage(p , &garbage);
    
    if (garbage){
    	printf("Error al final del comando con !!\n");
    	result = pipeline_destroy(result);
    }
    
    /* Tolerancia a espacios posteriores */
    return result;
}

 /*ENSURES:
 (NO SE) No se consumió más entrada de la necesaria
 (SI) El parser esta detenido justo luego de un \n o en el fin de archivo.
 (SI) Si lo que se consumió es un pipeline valido, el resultado contiene la
     estructura correspondiente.
 */
