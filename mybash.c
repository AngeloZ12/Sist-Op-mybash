#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "command.h"
#include "execute.h"
#include "parser.h"
#include "parsing.h"
#include "builtin.h"

#include "obfuscated.h"

static void show_prompt(void) {
    printf ("LosPibesMate> ");
    fflush (stdout);
}

int main(int argc, char *argv[]) {
    pipeline pipe;
    Parser input;
    bool quit = false;

    input = parser_new(stdin);
    while (!quit) {
        //ping_pong_loop(NULL);
        show_prompt();
        pipe = parse_pipeline(input);

        /* Hay que salir luego de ejecutar? */
        quit = parser_at_eof(input);
       if (pipe != NULL){
           execute_pipeline(pipe);
           pipe = pipeline_destroy(pipe);
       }
       else{
       		input = parser_destroy(input);
       		input = parser_new(stdin);
       }
    }
    parser_destroy(input); input = NULL;
    return EXIT_SUCCESS;
}

