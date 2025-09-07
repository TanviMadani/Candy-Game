/*
   AUTHOR:-TANVI S MADANI
   DOC:-
   OBJECTIVE:- CANDY GAME
*/
#include <stdio.h>
#include <conio.h>
#include <stdlib.h>
#include <time.h>
#include <dos.h>
int main(void)
{
	int candyX = 40, candyY = 2, boxX = 40, boxY = 22, score = 0, lifeline = 3, d = 0;
	char ch;
	srand(time(NULL));
	textbackground(BLUE);
start:
	clrscr();
	gotoxy(70, 5);
	cprintf("score :%d", score);
	gotoxy(70, 6);
	cprintf("lifeline :%d", lifeline);
	gotoxy(candyX, candyY);
	textcolor(GREEN);
	cprintf("0");
	gotoxy(boxX, boxY);
	textcolor(YELLOW);
	cprintf("#");
	gotoxy(boxX + 7, boxY);
	textcolor(YELLOW);
	cprintf("#");
	gotoxy(boxX, boxY + 1);
	textcolor(YELLOW);
	cprintf("########");
	if (kbhit())
	{
		ch = getch();
		switch (ch)
		{
		case 'a':
			if (boxX > 1)
			{
				boxX--;
			}
			break;
		case 'A':
			if (boxX > 1)
			{
				boxX--;
			}
			break;
		case 'D':
			if (boxX < 73)
			{
				boxX++;
			}
			break;
		case 'd':
			if (boxX < 73)
			{
				boxX++;
			}
			break;
		case 'x':
			exit(0);
		case 'X':
			exit(0);
		}
	}
	candyY++;
	if (candyY == 22)
	{
		d = candyX - boxX;
		if (d >= 0 && d <= 7)
		{
			score++;
		}
		else
		{
			lifeline--;
			if (lifeline == 0)
			{
				clrscr();
				gotoxy(40, 13);
				textcolor(RED);
				cprintf("GAME IS OVER");
				sound(1000);
				delay(100);
				nosound();
				getch();
				exit(0);
			}
		}
		candyY = 2;
		candyX = rand() % 73 + 1;
	}
	delay(300);
	goto start;
	return 0;
}
