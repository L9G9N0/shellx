#ifndef DISPATCHER_H
#define DISPATCHER_H

void dispatch_command(int argc, char **tokens);

int is_external_command(char *command); 

#endif