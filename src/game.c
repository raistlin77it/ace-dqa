#include "game.h"
#include <ace/utils/palette.h>
#include <ace/managers/key.h>
#include <ace/managers/game.h>
#include <ace/managers/system.h>
#include <ace/managers/viewport/simplebuffer.h>
#include <ace/managers/sprite.h>
#include <ace/managers/blit.h> // Blitting fns
#include <ace/managers/bob.h>
#include <ace/managers/joy.h>


#include <ace/managers/copper.h>

static tView *s_pView; // View containing all the viewports
static tVPort *s_pVpMain; // Viewport for playfield
static tSimpleBufferManager *s_pBuffer;

static tBitMap *s_pImage10;

static tBitMap *s_pPristineBuffer;

static tUwCoordYX s_tPlayerPosition;
static tBob s_tPlayerBob;
static tBitMap *s_pPlayerImage;
static tBitMap *s_pPlayerMask;

//static tCopBlock *c_prova;

static UBYTE s_ubPlayerMoveSpeed = 1;


//********** sprite ********
static tSprite *s_pSprite0;
static tBitMap *s_pSprite0Data;
//********** sprite ********


static void initGame() {
	
	s_tPlayerPosition.uwX = 100;
	s_tPlayerPosition.uwY = 100;
	
	paletteLoadFromPath("data/image10.plt", s_pVpMain->pPalette, 32);
	
	s_pImage10  = bitmapCreateFromPath("data/image10.bm", 0);

	blitCopy(s_pImage10, 0, 0, s_pBuffer->pBack, 0, 0, 320, 176, MINTERM_COOKIE);
	blitCopy(s_pImage10, 0, 0, s_pBuffer->pFront, 0, 0, 320, 176, MINTERM_COOKIE);

	bitmapDestroy(s_pImage10);
	

}


static void initViews() {
    // Setup screen and viewports.

  s_pView = viewCreate(0,
    TAG_VIEW_GLOBAL_PALETTE, 1,
  TAG_DONE);

  // Now let's do the same for main playfield
  s_pVpMain = vPortCreate(0,
    TAG_VPORT_VIEW, s_pView,
    TAG_VPORT_BPP, 5,
  TAG_DONE);

  s_pBuffer = simpleBufferCreate(0,
    TAG_SIMPLEBUFFER_VPORT, s_pVpMain,
    TAG_SIMPLEBUFFER_IS_DBLBUF, 1,
    TAG_SIMPLEBUFFER_BITMAP_FLAGS, BMF_CLEAR | BMF_INTERLEAVED,
  TAG_DONE);

  s_pPristineBuffer = bitmapCreate(320,256,5,BMF_INTERLEAVED);	

	
}

static void initSprites() {

  UBYTE offset;

  spriteManagerCreate(s_pView, 0);
  

  s_pSprite0Data = bitmapCreateFromPath("data/sprite.bm", 0);
  s_pSprite0 = spriteAdd(0, s_pSprite0Data); // Add sprite to channel 0
	
// here the sprite get  "loaded into the registers"
  s_pSprite0->wX = 100;
  s_pSprite0->wY = 80;
  s_pSprite0->uwHeight = 15;


// sprite chain
	
 	offset = s_pSprite0Data->BytesPerRow * 16 ; // the image has 1 blank row + 15 row actual sprite image + 1 blank row + 15 row actual sprite image
									   // so this is the offset to the other blank+sprite bitmap row (or i think)	


	UWORD uwVStart = s_pView->ubPosY + 120;		//
	UWORD uwVStop = uwVStart + 16;				// reuse of sprite 0		
	UWORD uwHStart = s_pView->ubPosX - 1 + 150; 	//

	//	like the sprite source in ace 
   	tHardwareSpriteHeader *pHeader = (tHardwareSpriteHeader*)(s_pSprite0Data->Planes[offset]);
	
	pHeader->uwRawPos = ((uwVStart << 8) | ((uwHStart) >> 1));
	pHeader->uwRawCtl = (UWORD) (
		(uwVStop << 8) |
		(0 << 7) |
		(BTST(uwVStart, 8) << 2) |
		(BTST(uwVStop, 8) << 1) |
		BTST(uwHStart, 0)
	);


}
	
static void initBobs() {
    // Init tilemap bob manager.
	bobManagerCreate(s_pBuffer->pFront, s_pBuffer->pBack,256);	
	
	// Player bob.
    s_pPlayerImage = bitmapCreateFromPath("data/dino.bm", 0);
    s_pPlayerMask = bitmapCreateFromPath("data/dino_mask.bm", 0);
    bobInit(&s_tPlayerBob, 32, 28, 1, s_pPlayerImage->Planes[0], s_pPlayerMask->Planes[0], 0, 0);
	
	// Finish bob init.
    bobReallocateBgBuffers();	
}

static void processInput() {

// This will loop every frame
	if(keyCheck(KEY_ESCAPE)) {
		gameExit();
	}
  
	if (keyCheck(KEY_UP) || joyCheck(JOY1_UP)) {
		s_tPlayerPosition.uwY = s_tPlayerPosition.uwY - s_ubPlayerMoveSpeed;
	}
	
	if (keyCheck(KEY_DOWN) || joyCheck(JOY1_DOWN)) {
		s_tPlayerPosition.uwY = s_tPlayerPosition.uwY + s_ubPlayerMoveSpeed;
	}
	
	if (keyCheck(KEY_LEFT) || joyCheck(JOY1_LEFT)) {
		s_tPlayerPosition.uwX = s_tPlayerPosition.uwX - s_ubPlayerMoveSpeed;
	}
	
	if (keyCheck(KEY_RIGHT) || joyCheck(JOY1_RIGHT)) {
        s_tPlayerPosition.uwX = s_tPlayerPosition.uwX + s_ubPlayerMoveSpeed;
        }
	
}


static void processBobs() {
	
	bobSetFrame(&s_tPlayerBob,bobCalcFrameAddress(s_pPlayerImage, 2 * s_tPlayerBob.uwHeight),bobCalcFrameAddress(s_pPlayerMask, 2 * s_tPlayerBob.uwHeight));
//	bobSetFrame(&s_tPlayerBob,&s_pPlayerImage->Planes[0][32*28*5],&s_pPlayerImage->Planes[0][32*28*5]);
	
	systemSetDmaBit(DMAB_BLITHOG, 1);
	
	bobBegin(s_pBuffer->pBack);
	
	s_tPlayerBob.sPos = s_tPlayerPosition;
	
	bobPush(&s_tPlayerBob);
	    
	bobEnd();
	
	systemSetDmaBit(DMAB_BLITHOG, 0);

}



void gameGsCreate(void) {

	initViews();
	initGame();
	initBobs();
	
	systemSetDmaBit(DMAB_SPRITE, 1); // Enable sprite DMA.	
	
	initSprites();
	

	// Load the view
	viewLoad(s_pView);

	systemUnuse();


}


void gameGsLoop(void) {
  
	processInput();


	processBobs();
	
	spriteProcessChannel(0); // Process first sprite channel...
	spriteProcess(s_pSprite0);

	copProcessBlocks();
	// End of game loop
	viewProcessManagers(s_pView);

	vPortWaitForEnd(s_pVpMain);
	
}

void gameGsDestroy(void) {
	
	systemUse();
	
	
	bitmapDestroy(s_pPlayerImage);
	bitmapDestroy(s_pPlayerMask);
	bitmapDestroy(s_pPristineBuffer);
	// Destroy bobs
	bobManagerDestroy();
	
	// This will also destroy all associated viewports and viewport managers
	viewDestroy(s_pView);
	
}