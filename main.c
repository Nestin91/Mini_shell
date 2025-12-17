/*
Name: Nestin Gregorios Sunny
Date: 17.12.2025

Description:
Minishell Project

Sample Input:
./a.out

Sample Output:
mini_shell$ echo $$
1036
mini_shell$ $?
mini_shell$ echo $?
0
mini_shell$ echo $SHELL
/bin/bash
mini_shell$ ls  
a.out  cmd.c  external_cmd.txt  king  main.c  main.h
*/

#include"main.h"

#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>

char prompt_string[20] = "mini_shell$";
char input_string[50];

int main()
{
    scan_input(prompt_string, input_string);
    return 0;
}
