#include "systemcalls.h"
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/syslog.h>
#include <sys/fcntl.h>



/**
 * @param cmd the command to execute with system()
 * @return true if the command in @param cmd was executed
 *   successfully using the system() call, false if an error occurred,
 *   either in invocation of the system() call, or if a non-zero return
 *   value was returned by the command issued in @param cmd.
*/
bool do_system(const char *cmd)
{

/*
 *  Call the system() function with the command set in the cmd
 *   and return a boolean true if the system() call completed with success
 *   or false() if it returned a failure
*/

    int ret_cmd;
    bool ok = false;
    
    openlog("do_system", LOG_PID, LOG_USER);

    ret_cmd = system(cmd);

    if(cmd == NULL && ret_cmd != 0)
    {
        syslog(LOG_DEBUG, "cmd NULL, shell available");
    }
    else if (ret_cmd == 0)
    {
        syslog(LOG_DEBUG, "cmd launched and exited with code 0");
        ok = true;
    }

    else if(ret_cmd == -1)
    {
        syslog(LOG_ERR, "child process could not be created/unable to retrieve its status");
    }
    else if(WIFEXITED(ret_cmd))
    {
        syslog(LOG_ERR, "cmd exit code: %d", WEXITSTATUS(ret_cmd));
    }
    else if(WIFSIGNALED(ret_cmd))
    {
        syslog(LOG_ERR, "cmd terminated by: %d", WTERMSIG(ret_cmd));
    }

    closelog();
    return ok;
}

/**
* @param count -The numbers of variables passed to the function. The variables are command to execute.
*   followed by arguments to pass to the command
*   Since exec() does not perform path expansion, the command to execute needs
*   to be an absolute path.
* @param ... - A list of 1 or more arguments after the @param count argument.
*   The first is always the full path to the command to execute with execv()
*   The remaining arguments are a list of arguments to pass to the command in execv()
* @return true if the command @param ... with arguments @param arguments were executed successfully
*   using the execv() call, false if an error occurred, either in invocation of the
*   fork, waitpid, or execv() command, or if a non-zero return value was returned
*   by the command issued in @param arguments with the specified arguments.
*/

bool do_exec(int count, ...)
{
    va_list args;
    va_start(args, count);
    char * command[count+1];
    int i;
    for(i=0; i<count; i++)
    {
        command[i] = va_arg(args, char *);
    }
    command[count] = NULL;
    // this line is to avoid a compile warning before your implementation is complete
    // and may be removed
    command[count] = command[count];

/*
 * TODO:
 *   Execute a system command by calling fork, execv(),
 *   and wait instead of system (see LSP page 161).
 *   Use the command[0] as the full path to the command to execute
 *   (first argument to execv), and use the remaining arguments
 *   as second argument to the execv() command.
 *
*/

    openlog("do_exec", LOG_PID, LOG_USER);

    pid_t child = fork();
    int status;
    bool ok = false;

    if (child == -1)
    {
        syslog(LOG_ERR, "failed to fork");   
    }
    else if (child == 0)
    {
        execv(command[0], command);

        //only reached if execv failed:
        syslog(LOG_ERR, "execv failed");
        _exit(EXIT_FAILURE);
    }
    else
    {
        syslog(LOG_DEBUG, "inside the parent, waiting...");

        if(wait(&status) == -1)
        {
            syslog(LOG_ERR, "wait failed");
        }
        else if(WIFEXITED(status))
        {
            if (WEXITSTATUS(status) == 0)
            {
                syslog(LOG_DEBUG, "cmd exited succesfully");
                ok = true;
            }
            else 
            {
                syslog(LOG_ERR, "cmd non-zero exit code: %d", WEXITSTATUS(status));
            }
        }
        else if(WIFSIGNALED(status))
        {
            syslog(LOG_ERR, "cmd terminated by: %d", WTERMSIG(status));
        }
    }
    closelog();
    va_end(args);

    return ok;
}

/**
* @param outputfile - The full path to the file to write with command output.
*   This file will be closed at completion of the function call.
* All other parameters, see do_exec above
*/
bool do_exec_redirect(const char *outputfile, int count, ...)
{
    va_list args;
    va_start(args, count);
    char * command[count+1];
    int i;
    for(i=0; i<count; i++)
    {
        command[i] = va_arg(args, char *);
    }
    command[count] = NULL;
    // this line is to avoid a compile warning before your implementation is complete
    // and may be removed
    command[count] = command[count];


/*
 * TODO
 *   Call execv, but first using https://stackoverflow.com/a/13784315/1446624 as a refernce,
 *   redirect standard out to a file specified by outputfile.
 *   The rest of the behaviour is same as do_exec()
 *
*/
    openlog("do_exec_redorect", LOG_PID, LOG_USER);
    int fd = open(outputfile, O_WRONLY | O_TRUNC | O_CREAT, 0644);

    if (fd < 0)
    {
        syslog(LOG_ERR, " open failed");
        closelog();
        va_end(args);
        return false;
    }

    pid_t child = fork();
    int status;
    bool ok = false;

    if (child == -1)
    {
        syslog(LOG_ERR, "failed to fork");
        close(fd);
    }
    else if (child == 0)
    {
        if (dup2(fd, STDOUT_FILENO) < 0)
        {
            syslog(LOG_ERR, "dup2 failed");
            _exit(EXIT_FAILURE);
        }
        close(fd);

        execv(command[0], command);

        //only reached if execv failed:
        syslog(LOG_ERR, "execv failed");
        _exit(EXIT_FAILURE);
    }
    else
    {
        close(fd);

        syslog(LOG_DEBUG, "inside the parent, waiting...");

        if(wait(&status) == -1)
        {
            syslog(LOG_ERR, "wait failed");
        }
        else if(WIFEXITED(status))
        {
            if (WEXITSTATUS(status) == 0)
            {
                syslog(LOG_DEBUG, "cmd exited succesfully");
                ok = true;
            }
            else 
            {
                syslog(LOG_ERR, "cmd non-zero exit code: %d", WEXITSTATUS(status));
            }
        }
        else if(WIFSIGNALED(status))
        {
            syslog(LOG_ERR, "cmd terminated by: %d", WTERMSIG(status));
        }
    }
    closelog();
    va_end(args);

    return ok;
}
