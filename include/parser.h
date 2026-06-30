#ifndef PARSER_H
#define PARSER_H

char **tokenize(char *line);
void free_tokens(char **tokens);

#endif