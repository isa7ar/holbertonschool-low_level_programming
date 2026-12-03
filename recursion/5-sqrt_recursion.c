#include "main.h"

/**
 * sqrt_helper - searches for the natural square root
 * @n: number to find the square root of
 * @i: current candidate
 *
 * Return: natural square root, or -1 if none exists
 */
int sqrt_helper(int n, int i)
{
	if ((long)i * i == n)
		return (i);

	if ((long)i * i > n)
		return (-1);

	return (sqrt_helper(n, i + 1));
}

/**
 * _sqrt_recursion - returns the natural square root
 * @n: number to find the square root of
 *
 * Return: natural square root, or -1 on failure
 */
int _sqrt_recursion(int n)
{
	if (n < 0)
		return (-1);

	return (sqrt_helper(n, 0));
}
