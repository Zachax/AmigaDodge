
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>

#include <dos/dosextens.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <graphics/rastport.h>
#include <graphics/gfxbase.h>

struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;

/* For hiding mouse pointer */
static UWORD blankPointer[6]
    __attribute__((section(".datachip"))) = {0};

/* Collision checkup function */
int CheckCollision(int ax, int ay, int aw, int ah,
                   int bx, int by, int bw, int bh)
{
    return ax < bx + bw &&
           ax + aw > bx &&
           ay < by + bh &&
           ay + ah > by;
}

/* Conversion for replacing missing sprintf*/
void UIntToString(unsigned long value, char *buffer)
{
    char digits[10];
    int count = 0;
    int i;

    do
    {
        digits[count++] = '0' + value % 10;
        value /= 10;
    }
    while (value != 0);

    for (i = 0; i < count; i++)
        buffer[i] = digits[count - i - 1];

    buffer[count] = '\0';
}

int main(void)
{
    struct Process *process;
    struct Message *wbStartupMsg = NULL;

    struct Window *window = NULL;
    struct IntuiMessage *imsg;
    struct NewWindow nw = {0};

    struct Screen *screen = NULL;
    struct NewScreen ns = {0};

    int done = 0;
    int result = 1;

	int gameOver = 0;
    unsigned long frames = 0;

    unsigned long score = 0;
    char scoreText[11];

    int playfieldTop = 35;

    unsigned long lastDrawnScore = ~0UL;

    /* Alusta Exec ja käsittele Workbench-käynnistys. */
    SysBase = *(struct ExecBase **)4UL;
    process = (struct Process *)FindTask(NULL);

    if (process->pr_CLI == 0)
    {
        wbStartupMsg = GetMsg(&process->pr_MsgPort);

        if (wbStartupMsg == NULL)
            goto cleanup;
    }

    /* Open graphics libraries. */
    IntuitionBase = (struct IntuitionBase *)
        OpenLibrary((CONST_STRPTR)"intuition.library", 0);

    if (IntuitionBase == NULL)
        goto cleanup;

    GfxBase = (struct GfxBase *)
        OpenLibrary((CONST_STRPTR)"graphics.library", 0);

    if (GfxBase == NULL)
        goto cleanup;

    /* Configure the custom screen. */
    ns.LeftEdge = 0;
    ns.TopEdge = 0;
    ns.Width = 320;
    ns.Height = 256;
    ns.Depth = 4;

    ns.DetailPen = 0;
    ns.BlockPen = 1;

    ns.ViewModes = 0;
    ns.Type = CUSTOMSCREEN;
    ns.DefaultTitle = (UBYTE *)"Amiga Dodge";

    screen = OpenScreen(&ns);

    if (screen == NULL)
        goto cleanup;

    /* ScreenToFront(screen);
    MoveScreen(screen, 0, -screen->TopEdge); */

    /* Configure the color palette. */
    enum PaletteColor
    {
        colorBG = 0,
        colorText = 1,
        colorUI1 = 2,
        colorUI2 = 3,
        colorPlayer = 4,
        colorEnemy = 5
    };
    SetRGB4(&screen->ViewPort, colorBG, 0, 0, 0);
    SetRGB4(&screen->ViewPort, colorText, 15, 15, 15);
    SetRGB4(&screen->ViewPort, colorUI1, 8, 8, 8);
    SetRGB4(&screen->ViewPort, colorUI2, 0, 5, 10);
    SetRGB4(&screen->ViewPort, colorPlayer, 15, 0, 0);
    SetRGB4(&screen->ViewPort, colorEnemy, 15, 15, 0);

    /* Define window. */
    nw.LeftEdge = 0;
    nw.TopEdge = 0;
    nw.Width = screen->Width;
    nw.Height = screen->Height;

    nw.Type = CUSTOMSCREEN;
    nw.Screen = screen;

    nw.DetailPen = 0; 
    nw.BlockPen = 1;

    nw.Title = (UBYTE *)"Sakari's First Amiga Graphics";

    nw.Flags = WFLG_CLOSEGADGET |
           WFLG_DRAGBAR |
           WFLG_DEPTHGADGET |
           WFLG_ACTIVATE |
           WFLG_SIMPLE_REFRESH;

    nw.IDCMPFlags = IDCMP_CLOSEWINDOW | IDCMP_RAWKEY;

    window = OpenWindow(&nw);
    if (window == NULL)
        goto cleanup;

    ShowTitle(screen, TRUE);
    SetPointer(window, blankPointer, 1, 16, 0, 0);

    int paletteIndex = 0;
    int paletteRed = 15;
    int paletteGreen = 0;
    int paletteBlue = 0;
    SetRGB4(&window->WScreen->ViewPort, 3, paletteRed, paletteGreen, paletteBlue); /* Change color */
    
    /* Draw into the window. */
    int x = 150;
	int y = 60;
	int size = 20;
	int speed = 2;

	int up = 0;
	int down = 0;
	int left = 0;
	int right = 0;

	int enemyX = 50;
	int enemyY = 40;
	int enemySize = 12;

	/* Speed vectors for the enemy*/
	int enemyVX = 2;
	int enemyVY = 1;

	/* Draw the player*/
	SetAPen(window->RPort, colorPlayer);
	RectFill(window->RPort,
			x, y, x + size - 1, y + size - 1);

    /* Draw the enemy */
	SetAPen(window->RPort, colorEnemy);
	RectFill(window->RPort,
			enemyX, enemyY,
			enemyX + enemySize - 1,
			enemyY + enemySize - 1);

	/* Hello Amiga graphics initial notes to the background. */
    SetAPen(window->RPort, colorText);
    Move(window->RPort, 10, 50);
    {
        const char text[] = "Hello Amiga graphics!";
        Text(window->RPort, (UBYTE *)text, sizeof(text) - 1);
    }

    Move(window->RPort, 10, 70);
    {
        const char text[] = "Close this window to exit.";
        Text(window->RPort, (UBYTE *)text, sizeof(text) - 1);
    }

    Move(window->RPort, 10, 90);
    {
        const char text[] = "Space restarts the game.";
        Text(window->RPort, (UBYTE *)text, sizeof(text) - 1);
    }

    Move(window->RPort, 10, 110);
    {
        const char text[] = "P.S. Sakari rulez but Sami is ok too.";
        Text(window->RPort, (UBYTE *)text, sizeof(text) - 1);
    }

    int direction = 1;

    /* Event loop. */
    while (!done)
	{
		/* Process pending input events. */
		while ((imsg = (struct IntuiMessage *)
				GetMsg(window->UserPort)) != NULL)
		{
			if (imsg->Class == IDCMP_CLOSEWINDOW)
				done = 1;

			if (imsg->Class == IDCMP_RAWKEY)
			{
				int pressed = !(imsg->Code & 0x80);

				switch (imsg->Code & 0x7F)
				{
					case 0x4C: up = pressed; break;
					case 0x4D: down = pressed; break;
					case 0x4E: right = pressed; break;
					case 0x4F: left = pressed; break;
					case 0x45:
						if (pressed)
							done = 1;
						break;
                    case 0x40: /* Space restarts the game - this could trigger its function instead actually*/
                        if (pressed && gameOver)
                            {
                                x = 150;
                                y = 60;

                                enemyX = 50;
                                enemyY = 40;

                                enemyVX = 2;
                                enemyVY = 1;

                                frames = 0;
                                score = 0;
                                gameOver = 0;

                                up = down = left = right = 0;

                                lastDrawnScore = ~0UL;

                                /* Clear the window interior. */
                                SetAPen(window->RPort, colorBG);
                                RectFill(window->RPort,
                                        window->BorderLeft,
                                        window->BorderTop,
                                        window->Width - window->BorderRight - 1,
                                        window->Height - window->BorderBottom - 1);
                            }
                        break;
				}
			}

			ReplyMsg((struct Message *)imsg);
		}

		if (done)
			break;

        if (gameOver)
        {
            WaitTOF();
            continue;
        }

		/* Update the object position. */
		int oldX = x;
		int oldY = y;

		if (up)    y -= speed;
		if (down)  y += speed;
		if (left)  x -= speed;
		if (right) x += speed;

		/* Keep the player object inside the window. */
		if (x < window->BorderLeft)
			x = window->BorderLeft;

		if (y < playfieldTop)
            y = playfieldTop;

		if (x + size > window->Width - window->BorderRight)
			x = window->Width - window->BorderRight - size;

		if (y + size > window->Height - window->BorderBottom)
			y = window->Height - window->BorderBottom - size;

		int oldEnemyX = enemyX;
		int oldEnemyY = enemyY;

		/* Update enemy position. */
		enemyX += enemyVX;
		enemyY += enemyVY;

		/* Bounce off horizontal boundaries. */
		if (enemyX <= window->BorderLeft ||
			enemyX + enemySize >= window->Width - window->BorderRight)
		{
			enemyX = oldEnemyX;
			enemyVX = -enemyVX;
		}

		/* Bounce off vertical boundaries. */
		if (enemyY <= window->BorderTop ||
			enemyY + enemySize >= window->Height - window->BorderBottom)
		{
			enemyY = oldEnemyY;
			enemyVY = -enemyVY;
		}

		/* Check for a collision between the player and enemy. */
        if (CheckCollision(x, y, size, size,
                        enemyX, enemyY, enemySize, enemySize))
        {
            gameOver = 1;
        }

        frames++;
        score = frames / 50;

        if (score != lastDrawnScore)
        {
            /* Clear the score area. */
            SetAPen(window->RPort, colorBG);
            RectFill(window->RPort, 10, 15, 140, 27);

            /* Draw the current score. */
            UIntToString(score, scoreText);

            int length = 0;

            while (scoreText[length] != '\0')
                length++;

            SetAPen(window->RPort, colorText);

            Move(window->RPort, 10, 25);
            Text(window->RPort, (UBYTE *)"Score: ", 7);
            Text(window->RPort, (UBYTE *)scoreText, length);

            lastDrawnScore = score;
        }

        if (gameOver)
        {
            const char message[] = "GAME OVER";

            SetAPen(window->RPort, colorText);
            Move(window->RPort, 120, 75);
            Text(window->RPort, (UBYTE *)message,
                sizeof(message) - 1);
        }

		/* Synchronize with the display refresh. */
		WaitTOF();

        /* Crazy palette cycling effect. */
        paletteRed += direction;
        if (paletteRed == 15 || paletteRed == 0)
            direction = -direction;
        SetRGB4(&window->WScreen->ViewPort, colorUI2, paletteRed, paletteGreen, paletteBlue); /* Change color */

		/* Redraw stuff. */
		/* Erase previous object positions. */
		SetAPen(window->RPort, colorBG);

		RectFill(window->RPort,
				oldX, oldY,
				oldX + size - 1,
				oldY + size - 1);

		RectFill(window->RPort,
				oldEnemyX, oldEnemyY,
				oldEnemyX + enemySize - 1,
				oldEnemyY + enemySize - 1);

		/* Draw the player. */
		SetAPen(window->RPort, colorPlayer);

		RectFill(window->RPort,
				x, y,
				x + size - 1,
				y + size - 1);

		/* Draw the enemy. */
		SetAPen(window->RPort, colorEnemy);

		RectFill(window->RPort,
				enemyX, enemyY,
				enemyX + enemySize - 1,
				enemyY + enemySize - 1);
	}

    result = 0;

cleanup:
    if (window != NULL)
    {
        ClearPointer(window);
        CloseWindow(window);
    }

    if (screen != NULL)
        CloseScreen(screen);

    if (GfxBase != NULL)
        CloseLibrary((struct Library *)GfxBase);

    if (IntuitionBase != NULL)
        CloseLibrary((struct Library *)IntuitionBase);

    if (wbStartupMsg != NULL)
    {
        Forbid();
        ReplyMsg(wbStartupMsg);
    }

    return result;
}