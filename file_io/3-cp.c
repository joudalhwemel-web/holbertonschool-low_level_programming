#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/**
 * close_fd - closes a file descriptor, exits with 100 on failure
 * @fd: the file descriptor
 */
void close_fd(int fd)
{
	if (close(fd) == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't close fd %d\n", fd);
		exit(100);
	}
}

/**
 * fail - prints an error about a file, closes fds and exits
 * @code: the exit code (98 or 99)
 * @name: the file name to print
 * @fd1: first fd to close, or -1
 * @fd2: second fd to close, or -1
 */
void fail(int code, char *name, int fd1, int fd2)
{
	if (code == 98)
		dprintf(STDERR_FILENO, "Error: Can't read from file %s\n", name);
	else
		dprintf(STDERR_FILENO, "Error: Can't write to %s\n", name);
	if (fd1 != -1)
		close_fd(fd1);
	if (fd2 != -1)
		close_fd(fd2);
	exit(code);
}

/**
 * main - copies the content of a file to another file
 * @argc: the number of arguments
 * @argv: the arguments
 *
 * Return: 0 on success
 */
int main(int argc, char *argv[])
{
	int fd_from, fd_to;
	ssize_t r, w;
	char buf[1024];

	if (argc != 3)
	{
		dprintf(STDERR_FILENO, "Usage: cp file_from file_to\n");
		exit(97);
	}
	fd_from = open(argv[1], O_RDONLY);
	if (fd_from == -1)
		fail(98, argv[1], -1, -1);
	fd_to = open(argv[2], O_CREAT | O_WRONLY | O_TRUNC, 0664);
	if (fd_to == -1)
		fail(99, argv[2], fd_from, -1);
	while ((r = read(fd_from, buf, 1024)) > 0)
	{
		w = write(fd_to, buf, r);
		if (w == -1 || w != r)
			fail(99, argv[2], fd_from, fd_to);
	}
	if (r == -1)
		fail(98, argv[1], fd_from, fd_to);
	close_fd(fd_from);
	close_fd(fd_to);
	return (0);
}
