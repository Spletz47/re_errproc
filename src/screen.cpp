#include <avm/tv.h>
#include <avm/drc.h>

#include <scffnd_ScalableFontEngine.h>

#include <dmae/mem.h>

#include <error.cpp>

#define THRESH 2147483648.0; // I decided to make this a defined value after I'd already defined it in a bunch of functions so I need to go back

typedef enum _screenTarget {
   SCREEN_TARGET_TV = 0;
   SCREEN_TARGET_DRC = 1;
};

bool Rendering;

bool TVEnabled;
bool DRCEnabled;

bool TVEnabledReleaseForeground;
bool DRCEnabledReleaseForeground;

AVMTvResolution TVRes;
void* callback = nullptr;

_Screen TVBuffer;
_Screen DRCBuffer;

s32 scFontError;

uint32_t TVBuffAttrUnk;

typedef struct ScreenFlipState {
    uint32_t cycleSize;
    uint32_t nextIndex;
    uint32_t curIndex;
    uint32_t frameBufSize;
    void *nextTVBuffer;
    void *currTVBuffer;
    void *frameTable[14];
} ScreenFlipState;

ScreenFlipState TVFlipState;
ScreenFlipState DRCFlipState;

OSThreadQueue threadq50;
OSThreadQueue threadq60;

uint32_t unk

typedef struct _Screen {
    uint32_t flags;             // usually 0xFF
    uint32_t width;             // display width  (alias: TVWidthX)
    uint32_t height;            // display height (alias: TVHeightY)
    uint32_t pitch;             // bytes per row (width * 4 typically)
    uint32_t width2;            // duplicate or aligned width (sometimes same as width)
    uint32_t unk_5;             
    uint32_t unk_6;             
    uint32_t unk_7;             
    uint32_t unk_8;             
    uint32_t modeValue;         // e.g. 1, 2, 3, 5  (matches tvMode)
    uint32_t pixelFormat;       // always set to 2 (likely bytes/pixel or colour format)
    uint32_t unk_0b;            
    uint32_t unk_0c;            
    uint32_t buffersize;        // total bytes = width * height * 4
    uint32_t bufPtr0;           // pointer to start of framebuffer
    uint32_t bufPtr1;           // same as bufPtr0
    uint32_t bufEnd;            // bufPtr + bufferBytes
    uint32_t unk_11;            // same as bufEnd
    uint32_t unk_12;
    uint32_t unk_13;
} _Screen;

//temp
//included in scffnd_ScalableFontEngine.h
struct ScGlyphMap{
	//
	void*     pInternal;
	//
	s32 size;
	//
	s16 loX;
	//
	s16 hiY;
	//
	s16 idX;
	//
	s16 idY;
	//
	ScFixed dX;
	//
	ScFixed dY;
	//
	s16 width;
	//
	s16 height;
	//
	s16 bpl;
	//
	u8 embedded;
	//
	s16 bitsPerPixel;
	//
	u16 type;
	//
	u8 bits[1];
};

typedef struct FontRenderInfo {
  ScGlyphMap glyphmap;
  uint unkScaleInfo;
  uint32_t colour;
  uint scale;
  uint32_t unk1; //cellBaseWidth ?
  int glyphScale;
  uint misc; //lineSpacingEx ?
};

typedef struct CursorState {
  int32_t cursorX;
  int32_t cursorY;
  int32_t cursorBaseX; //?
  int32_t cursorBaseY: //?
//OSMutex mutex;
}

void SetAvmEnable(_screenTarget screen, bool enable) {
  bool inForeground = OSGetForegroundBucket(0, 0);
   if (inForeground != false) {
    if (screen == SCREEN_TARGET_TV) {
      TVEnabled = enable;
      AVMSetTVEnable(enable);
    }
    if (screen == SCREEN_TARGET_DRC) {
      DRCEnabled = enable;
      AVMSetDRCEnable(enable);
   }
}
}

int ScreenSaveCallback(void) {
  OSSavesDone_ReadyToRelease();
  return 0;
}

//__ClearLastFrame__F13_ScreenTarget
void ClearLastFrame(_screenTarget screen) {
if (screen == SCREEN_TARGET_TV) {
    void* savedFramePtr = __OSGetSavedFramePtrForWrite(2);
    DMAEFillMem(savedFramePtr, 0xff, TVFlipState.frameBufSize >> 2); 
    DMAEWaitDone();
  }
  else {
    if (screen != SCREEN_TARGET_DRC) {
      COSWarn(1, "SCREEN: Error: Unsupported target.\n");
      return;
    }
    savedFramePtr = __OSGetSavedFramePtrForWrite(4);
    DMAEFillMem(savedFramePtr, 0xff, DRCFlipState.frameBufSize >> 2);
    DMAEWaitDone();
  }
return;
}

int ScreenCallbackAcquiredForeground(void) {
  void* vsyncCallback;
  uint32_t unkAvmAttrs[4];
  unkAvmAttrs[0] = 3;
  unkAvmAttrs[1] = 0;
  unkAvmAttrs[2] = 1;
  unkAvmAttrs[3] = 2;
  AVMSetRenderAttr(2, 0, &unkAvmAttrs, 1); //shift bytes per pixel by 2, RGBA8 format (basically either R8_G8_B8_A8_UNORM or R8_G8_B8_A8_SRGB)
  int res = AVMGetTvScanMode(&TVRes);
  
  #ifdef DEBUG
  if (res == 0) {
    OSPanic("screen.cpp", 0x13a, "Failed assertion !\"SCREEN: AVM get scan mode is failed.\\n\"") //in debug build. Weird because the function can only return 1
  }
  #endif

  vsyncCallback = &__VsyncCallback60;
    if (TVRes == AVM_TV_RESOLUTION_576I) {
        vsyncCallback = &__VsyncCallback50;
    }
    AVMSetTVVsyncCallback(vsyncCallback, 0);
    AVMSetDRCVysyncCallback(&__VsyncCallback60, 0);
    AVMSetTVBufferAttr(2, TVBuffer.mode, 0);
    AVMSetTVScale(TVBuffer.width, TVBuffer.height);
    __DRCSetRenderMode(DRCBuffer.mode);
    ScreenEnableEX(SCREEN_TARGET_TV, TVEnabled);
    ScreenEnableEX(SCREEN_TARGET_DRC, DRCEnabled);
  return 0;
}

int ScreenCallbackReleaseForground(void) {
  TVEnabledReleaseForeground = TVEnabled;
  void* clearCallback = &__VsyncCallback60;
  DRCEnabledReleaseForeground = DRCEnabled;
  
  if (TVRes == AVM_TV_RESOLUTION_576I) {
    clearCallback = &__VsyncCallback50;
  }
  
  AVMClearTVVsyncCallback(clearCallback);
  AVMClearDRCVysyncCallback(&__VsyncCallback60);
  __ClearLastFrame(SCREEN_TARGET_TV);
  __ClearLastFrame(SCREEN_TARGET_DRC);
  return 0;
}

void __VsyncCallback60(void) {
   OSWakeupThread(&threadq60);
    return;
}

void __VsyncCallback50(void) {
    OSWakeupThread(&threadq50);
    return;
}

void ScreenInit(void) {
  uint32_t unkAvmAttrs[4];
    void* vsyncCallback;
  if (Rendering == false) {
    Rendering = true;
    ScreenEnableEx(0, false);
    ScreenEnableEx(1, false);
    unkAvmAttrs[0] = 2;
    unkAvmAttrs[1] = 1;
    unkAvmAttrs[2] = 0;
    unkAvmAttrs[3] = 3;
    AVMSetRenderAttr(2, 0, &unkAvmAttrs, 1); //shift bytes per pixel by 2, RGBA8 format (basically either R8_G8_B8_A8_UNORM or R8_G8_B8_A8_SRGB)
    int res = AVMGetTvScanMode(&TVRes);

    #ifdef DEBUG
    if (res == 0) {
        OSPanic("screen.cpp", 0x16f, "Failed assertion !\"SCREEN: AVM get scan mode is failed.\\n\"");
    }
    #endif

    //set Vsync callback
    vsyncCallback = &__VsyncCallback60;
    if (TVRes == AVM_TV_RESOLUTION_576I) {
        vsyncCallback = &__VsyncCallback50;
    }

    AVMSetTVVsyncCallback(vsyncCallback, 0);

    bool drhvcap = AVMIsDRHVideoCaptureOn();
    if (drhvcap == false) {
      AVMSetDRHVideoCapture(true);
    }
    AVMSetDRCVysyncCallback(&__VsyncCallback60, 0);
    ProcUIInitEx(ScreenSaveCallback(), 0);
    ProcUIRegisterCallback(PROCUI_CALLBACK_ACQUIRE, ScreenCallbackAcquiredForground(), 0, 300);
    ProcUIRegisterCallback(PROCUI_CALLBACK_RELEASE, ScreenCallbackReleaseForground(), 0, 300);
  }
}

int __CheckScFontError(int error, const char* function) {
    if (error != 0) {
        COSWarn(1, "SCREEN: SC Font %s Error: %d \n", function, error);
        scFontError = -error
            return 0;
    }
    scFontError = error
        return 1;
}

OSMutex tvMutex;
OSMutex drcMutex;
std::string ScreenFont = "ScreenFont";
FontRenderInfo tvFontRenderInfo;
FontRenderInfo drcFontRenderInfo;
//void __FontInitImpl__F13_ScreenTarget9_osSharedUiN23
//I'm honestly extremely confused as to what this does and I'm just sort of copying it down from Ghidra on the fly. It might be extremely botched. Its clearly some library function used in programs, it likely just always produces the same output for the error proces, so the set parameters could likely just be predetermined and put in statically.
void __FontInitImpl(_screenTarget screen, OSSharedDataType shared, uint scale, uint glyphParam, uint misc) {
    void* mutex = (screen == SCREEN_TARGET_TV) ? &tvMutex : &drcMutex //idk
    OSInitMutex(&mutex);
    OSLockMutex(&mutex);
    if ((screen != SCREEN_TARGET_TV) || ((TVRes != AVM_TV_RESOLUTION_480I && (TVRes != AVM_TV_RESOLUTION_576I)))) goto LoadSharedData;
    //I have written these operations very inconsistently accross this decompilation as I am lazy. Need to go back and fix stuff up where necessary.
    const double THRESH = 2147483648.0;
    const double VAL = (2.0 / 3.0);
    float fScale = (float)((double)(uint32_t)scale * VAL);
    if (THRESH <= (double)fScale) {
      float fGlyphSize = (float)((double)(uint32_t)glyphParam * VAL);
      scale = (int)((double)(uint32_t)fScale - THRESH) + 0x80000000;
      if ((double)fGlyphSize >= THRESH) goto ConvertGlyph_Wrapped;
    ConvertGlyph_Normal:
      glyphParam = (int)fGlyphSize;
    }
    else {
      scale = (uint32_t)fScale;
      fGlyphSize = (float)((double)glyphParam * VAL);
      if (fGlyphSize < THRESH) goto ConvertGlyph_Normal;
    ConvertGlyph_Wrapped:
      glyphParam = (int)((double)fGlyphSize - THRESH) - 0x80000000;
    }

    fScale = (float)((double)(uint32_t)misc * VAL);
    if ((double)fScale < THRESH) {
      misc = (uint32_t)fScale;
    }
    else {
      misc = (int)((double)fScale - THRESH) + 0x80000000;
    }
    LoadSharedData:
    void* sharedData = 0;
    uint32_t sharedSize = 0;

    #ifdef NDEBUG
    //NDEBUG build does not get a result value
    OSGetSharedData(shared, 0, &sharedData, &sharedSize);
    #endif

    #ifdef DEBUG
    uint32_t sharedRes = OSGetSharedData(shared, 0, &sharedData, &sharedSize);
    if (sharedRes = false) {
      OSPanic("screen.cpp",0x3f4, "Failed assertion !\"SCREEN: Shared Font data coult not be located.\\n\"");
    }
    #endif

    scffnd::ScalableFontEngine::LoadFont(sharedData, 0, sharedSize, ScreenFont);
    s32 err = scffnd::ScalableFontEngine::GetError();
    uint32_t res = __CheckScFontError(err, "LoadFont");
    if (res != 0) {
      scffnd::ScalableFontEngine::SetFont(ScreenFont);
      err = scffnd::ScalableFontEngine::GetError();
      res = __CheckScFontError(res, "SetFont");
      if (res != 0) {
        scffnd::ScalableFontEngine::SetScale(scale << 0x10, 0, 0, scale << 0x10);
        err = scffnd::ScalableFontEngine::GetError();
        res = __CheckScFontError(err, "SetScale");
        if (res != 0) {
          ScGlyphMap* glyphmap = scffnd::ScalableFontEngine::GetGlyphmap(0x20, 8);
          //theres definitely a way more efficient and clean way to do this but I'm just trying to sort of match what Ghidra says it does
          (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphmap : &drcFontRenderInfo->glyphmap) = glyphmap;
          err = scffnd::ScalableFontEngine::GetError();
          res = __CheckScFontError(err, "GetGlyphmap");
          if (res != 0) && ((screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphmap : &drcFontRenderInfo->glyphmap) != (uint*)0x0) {
            scffnd::ScalableFontEngine::ReleasesGlyph((screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphmap : &drcFontRenderInfo->glyphmap));
            err = scffnd::ScalableFontEngine::GetError();
            res = __CheckScFontError(err, "ReleasesGlyphmap");
            if (res != 0) {
              (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->unkScaleInfo : &drcFontRenderInfo->unkScaleInfo) = scale >> 1;
              (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->colour : &drcFontRenderInfo->colour) = 0xffffffff;
              (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->scale : &drcFontRenderInfo->scale) = scale;
              (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->unk1 : &drcFontRenderInfo->unk1) = 0;
              (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphScale : &drcFontRenderInfo->glyphScale) = glyphParam;
              (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->misc : &drcFontRenderInfo->misc) = misc;
            }
          }
        }
      }
    }
    OSUnlockMutex(&mutex);
    return;
}

static uint8_t g_screen_heaps[NUM_SCREENS][SCREEN_HEAP_SIZE];

//OSSharedDataType is interally called _osShared
void ScreenFontInitEx(_screenTarget screen, OSSharedDataType shared, uint size, int glyphParam, int misc) {
    void* pHeap = (void*)g_screen_heaps[screenTarget];
    s32 res = scffnd::ScalableFontEngine::Initialize(pHeap, SCREEN_HEAP_SIZE);
    res = scffnd::ScalableFontEngine::GetError();
    res = __CheckScFontError(res, "Initialize")
        if (res != 0) {
           __FontInitImpl(screen, shared, size, glyphParam, misc);
    }
}

//__TVCnfInit(_Screen *, void *, _ScreenTVMode)
//I've just copy pasted this down exactly (for now) because this is slightly tedious
void __TVCnfInit(_Screen* TVBuffer, void* buf, int tvMode) {

  void *pvVar1;
  int iVar2;
  int iVar3;
  uint32_t uVar4;
  
  if (tvMode == 0) {
    TVBuffer[1] = 0;
    TVBuffer[4] = 0;
    TVBuffer[2] = 0;
    TVBuffer[0xd] = 0;
    TVBuffer[8] = 0;
    TVBuffer[3] = 0;
    TVBuffer[7] = 0;
    TVBuffer[9] = 0;
    TVBuffer[6] = 0;
    TVBuffer[5] = 0;
    TVBuffer[0x12] = 0;
    *TVBuffer = 0xff;
    TVBuffer[0xf] = buf;
    TVBuffer[0xb] = 1;
    TVBuffer[0xc] = 0;
    TVBuffer[0x10] = buf;
    TVBuffer[0xe] = buf;
    TVBuffer[10] = 2;
    TVBuffer[0x13] = 0;
    TVBuffer[0x11] = buf;
    return;
  }
  if (tvMode != 1) {
    if (tvMode == 2) {
      iVar2 = 0x1e0;
      TVBuffer[1] = 0x356;
      uVar4 = 2;
      iVar3 = 0xd80;
      TVBuffer[4] = 0x360;
    }
    else {
      if (tvMode == 5) {
        TVBuffer[4] = 0x780;
        TVBuffer[2] = 0x438;
        TVBuffer[5] = 0;
        TVBuffer[1] = 0x780;
        TVBuffer[0xd] = 0x7e9000;
        TVBuffer[7] = 0;
        TVBuffer[6] = 0;
        TVBuffer[9] = 5;
        TVBuffer[3] = 0x1e00;
        TVBuffer[8] = 0;
        TVBuffer[0x12] = 0;
        *TVBuffer = 0xff;
        TVBuffer[0xf] = buf;
        TVBuffer[0xb] = 1;
        TVBuffer[0xc] = 0;
        TVBuffer[0x10] = buf;
        TVBuffer[0xe] = (int)buf + 0x7e9000;
        TVBuffer[10] = 2;
        TVBuffer[0x13] = 0;
        TVBuffer[0x11] = (int)buf + 0x7e9000;
        return;
      }
      iVar2 = 0x2d0;
      TVBuffer[1] = 0x500;
      iVar3 = 0x1400;
      uVar4 = 3;
      TVBuffer[4] = 0x500;
    }
    TVBuffer[2] = iVar2;
    TVBuffer[7] = 0;
    TVBuffer[3] = iVar3;
    TVBuffer[0xd] = iVar3 * iVar2;
    TVBuffer[5] = 0;
    TVBuffer[9] = uVar4;
    TVBuffer[6] = 0;
    TVBuffer[8] = 0;
    TVBuffer[0x12] = 0;
    *TVBuffer = 0xff;
    TVBuffer[0x10] = buf;
    TVBuffer[0xb] = 1;
    TVBuffer[0xf] = buf;
    TVBuffer[10] = 2;
    pvVar1 = (void *)((int)buf + iVar3 * iVar2);
    TVBuffer[0xc] = 0;
    TVBuffer[0x11] = pvVar1;
    TVBuffer[0xe] = pvVar1;
    TVBuffer[0x13] = 0;
    return;
  }
  TVBuffer[4] = 0x280;
  TVBuffer[2] = 0x1e0;
  TVBuffer[5] = 0;
  TVBuffer[1] = 0x280;
  TVBuffer[0xd] = 0x12c000;
  TVBuffer[7] = 0;
  TVBuffer[6] = 0;
  TVBuffer[9] = 1;
  TVBuffer[3] = 0xa00;
  TVBuffer[8] = 0;
  TVBuffer[0x12] = 0;
  *TVBuffer = 0xff;
  TVBuffer[0xf] = buf;
  TVBuffer[0xb] = 1;
  TVBuffer[0xc] = 0;
  TVBuffer[0x10] = buf;
  TVBuffer[0xe] = (int)buf + 0x12c000;
  TVBuffer[10] = 2;
  TVBuffer[0x13] = 0;
  TVBuffer[0x11] = (int)buf + 0x12c000;
  return;
}

//__DRCCnfInit(_Screen *, void *, _ScreenDRCMode)
void __DRCCnfInit(_Screen* DRCBuffer, void* buf, int drcMode) {

  uint32_t uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  
  if (drcMode == 0) {
    DRCBuffer[7] = 0;
    uVar4 = 0;
    DRCBuffer[8] = 0;
    iVar2 = 0;
    DRCBuffer[5] = 0;
    uVar3 = 2;
    DRCBuffer[0xd] = 0;
    DRCBuffer[2] = 0;
    DRCBuffer[4] = 0;
    DRCBuffer[9] = 1;
    DRCBuffer[1] = 0;
    DRCBuffer[6] = 0;
    DRCBuffer[10] = 2;
    DRCBuffer[3] = 0;
    DRCBuffer[0xc] = 0;
    *DRCBuffer = 0xff;
    DRCBuffer[0xb] = 1;
  }
  else {
    if (drcMode == 2) {
      uVar3 = 4;
      DRCBuffer[1] = 0x356;
      uVar1 = 2;
      DRCBuffer[4] = 0x360;
    }
    else {
      uVar3 = 2;
      DRCBuffer[1] = 0x356;
      uVar1 = 1;
      DRCBuffer[4] = 0x360;
    }
    DRCBuffer[10] = uVar3;
    iVar2 = 0x195000;
    DRCBuffer[8] = 0;
    DRCBuffer[7] = 0;
    DRCBuffer[0xd] = 0x195000;
    DRCBuffer[2] = 0x1e0;
    DRCBuffer[3] = 0xd80;
    DRCBuffer[5] = 0;
    DRCBuffer[6] = 0;
    DRCBuffer[9] = uVar1;
    DRCBuffer[0xb] = 1;
    *DRCBuffer = 0xff;
    DRCBuffer[0xc] = 0;
    uVar4 = 0;
  }
  do {
    uVar5 = uVar4 + 1;
    DRCBuffer[uVar4 + 0x10] = (void *)((int)buf + uVar4 * iVar2);
    uVar4 = uVar5;
  } while (uVar5 < uVar3);
  DRCBuffer[0xe] = DRCBuffer[0x11];
  DRCBuffer[0xf] = DRCBuffer[0x10];
  return;
}  


//__DRCSetRenderMode(_ScreenDRCMode)
void __DRCSetRenderMode(int drcMode) {
    AVMSetDRCBufferAttr(2, drcMode, 0);
    AVMSetDRCScale(DRCBuffer.width, DRCBuffer.height);
    AVMSetDRCScanMode(drcMode != 1);
    return;
}

void ScreenSetTVBuffer(void* tvBufAlloc, uint32_t tvBufSize, int tvMode) {
    if ((tvMode == 3) && ((TVRes == AVM_TV_RESOLUTION_480I || (TVRes == AVM_TV_RESOLUTION_576I)))) {
        tvMode = 2;
    }
    __TVCnfInit(&TVBuffer, tvBufAlloc, tvMode);
    AVMSetTVBufferAttr(2, TVBuffer.mode, 0);
    AVMSetTVScale(TVBuffer.width, TVBuffer.width);
    return;
}

void ScreenSetDRCBuffer (void* drcBufAlloc, uint32_t drcBufSize, int drcMode) {
    __DRCCnfInit(&DRCBuffer, drcBufAlloc, drcMode);
    __DRCSetRenderMode(drcMode);
}

void* __GetNextBufferEA(_screenTarget screen) {
  // Check this.
  if (screen == SCREEN_TARGET_TV) {
    return NextTvBuffer;
  }
  if (screen == SCREEN_TARGET_DRC) {
    return NextDRCBuffer;
  }
  return nullptr;
}

void ScreenClearBufferEx(_screenTarget screen, uint32_t* bufStore) {
  // According to Ghidra's decompiler, the function uses more memory based operations
  // This function needs to be checked. It is definitely not accurate.
    if (screen == SCREEN_TARGET_TV) {
      &TVBuffer = *bufStore;
    }
    else if (screen == SCREEN_TARGET_DRC) {
      &DRCBuffer = *bufStore;
    }
    void* nextBuf = __GetNextBufferEA(screen);
    DCFlushRange(nextBuf, screen : ? TVBuffer.buffersize : DRCBuffer.buffersize); // not incredibly accurate
    DMAEFillMem(nextBuf, screen : ? &TVBuffer : &DRCBuffer, (screen : ? TVBuffer.buffersize : DRCBuffer.buffersize) >> 2);
    DMAEWaitDone();
    return;
}

void ScreenSetFontColorEx(_screenTarget screen, uint32_t* colour) {
    (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->colour : &drcFontRenderInfo->colour) = *colour;
    return;
}

void ScreenSetFontSize(_screenTarget screen, uint32_t size) {
    if (screen == SCREEN_TARGET_TV) && (TVRes == AVM_TV_RESOLUTION_480I) || (TVRes == AVM_TV_RESOLUTION_576I) {
      //needs to be checked
      uint32_t u = size;
      double d = (double)u * 0.667;
      const double THRESH = 2147483648.0;
      if (d >= THRESH) {
            int32_t part = (int32_t)(d - THRESH);
            adjustedSize = (int32_t)((int64_t)part + (int64_t)INT_MIN);
        } 
        else {
            adjustedSize = (int32_t)d;
        }
    }
    // unk is some address stuff. SDK says it only has 4 input args. Maybe this is a decompiler error? Function needs to be done properly
    scffnd::ScalableFontEngine::SetScale(unk, size << 0x10, 0, 0, size << 0x10);
    s32 error = scffnd::ScalableFontEngine::GetError();
    __CheckScFontError(error, "SetScale");
    return;
}

uint32_t GetScreenWidth(_screenTarget screen) {
  // according to the Ghidra decompiler, the function is more address based, but this functions the same.
  if (screen == SCREEN_TARGET_TV) {
    return TVBuffer.width;
  }
  if (screen == SCREEN_TARGET_DRC) {
    return DRCBuffer.width;
  }
  return 0;
}

uint32_t ScreenGetFontSize(_screenTarget screen) {
  return (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->scale : &drcFontRenderInfo->scale);
}

calcCenterGridX(_screenTarget screen) {
 uint32_t width = GetScreenWidth(screen);
 uint32_t fontSize = GetScreenFontSize(screen);
 uint32_t cells = width / fontSize;     
 float f = (float)cells;               
 return (double)f; 
 // return (double)(float)((double)CONCAT44(0x43300000,uVar1 / uVar2) - 4503599627370496.0). I'm pretty sure the way I've done it is accurate?
}

//ScreenUTF8to32(char const *, unsigned int *)
//Is the return value a pointer?
uint32_t* ScreenUTF8to32(const char* inBuf, uint32_t* outBuf) {

unsigned char firstByte = *(unsigned char *)inBuf;
uint32_t byteVal = (uint)firstByte;
uint32_t *inPtr = (unsigned char *)inBuf; //Check this

if (byteVal == 0) || (inPtr = (inBuf + 1), (firstByte & 0x80) == 0) {
    uint countEx = 0;
    ValidateCodepoint: //idk what to call this label
    if (byteVal < 0x80) {
      if (countEx != 0) {
        return 0;
      }
    }
    else if (byteVal < 0x800) {
      if (countEx != 1) {
        return 0;
      }
    }
    else  {
    if (byteVal < 0x10000) && (countEx != 2) {
        return 0;
      }
    if (0x7ff < byteVal - 0xd800) {
      *outBuf = byteVal;
      return inPtr;
    }
else {
  if ((firstByte & 0xe0) != 0xc0) {
    if ((firstByte & 0xf8) != 0xf0) {
      return 0;
    }
    uint count = 0;
    countEx = 3;
    byteVal = firstByte & 7;
    goto ReadContinuationBytes;
  }
  byteVal = firstByte & 0xf;
  firstByte = *inPtr;
  countEx = 2;
  }
  count = 0;
  inPtr = inBuf + 2;
  while ((firstByte & 0xc0) == 0x80) {
    count++;
    byteVal = byteVal << 6 | firstByte & 0x3f;
    if (countEx <= count) goto ValidateCodepoint;
    ReadContinuationBytes:
    firstByte = *inPtr;
    inPtr++;
    }
  }
  return 0;
}

int __GetCharIdx(_screenTarget screen, uint id) {
  BOOL bRes = scffnd::ScalableFontEngine::CheckGlyphExist(id);
  if (bRes) {
    ScGlyphMap* map = scffnd::ScalableFontEngine::GetGlyphmap(id, 8);
    s32 err = scffnd::ScalableFontEngine::GetError();
    int res =__CheckScFontError(err, "GetGlyphmap");
    if  ((res != 0) && (map != 0)) {
      scffnd::ScalableFontEngine::ReleasesGlyph((screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphmap : &drcFontRenderInfo->glyphmap));
      err = scffnd::ScalableFontEngine::GetError();
      int res =__CheckScFontError(err, "ReleasesGlyph");
      if (res != 0) {
        return (map->idX + (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphScale : &drcFontRenderInfo->glyphScale));
      }
    }
  }
  return 0;
}

uint32_t ScreenGetInputStringWidth(_screenTarget screen, const char* string) {
  void* mutex = (screen == SCREEN_TARGET_TV ? &tvMutex : &drcMutex); //idk
  OSLockMutex(&mutex);
  byte curByte = *string;
  uint totalWidth = 0;
  do {
    while (true) {
      if (curByte == 0) {
        OSUnlockMutex(&mutex);
        return totalWidth;
      }
      ScreenUTF8to32(string, uint out32);
      if (out32 < 0x1001) break;
      int charWidth = __GetCharIdx(screen, out32[0]);
      string += 3;
      curByte = *string;
    AddToTotalWidth:
    totalWidth = totalWidth + charWidth;
    }
    if (0x7e < out32[0]) {
      charWidth = __GetCharIdx(screen, out32[0]);
      string += 2;
      curByte = *string;
      goto AddToTotalWidth;
    }
    if (*string == 9) {
      //ok
      totalWidth = (totalWidth / ((screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->unkScaleInfo : &drcFontRenderInfo->unkScaleInfo) + (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphScale : &drcFontRenderInfo->glyphScale)) + 4 & 0xfffffffc) * ((screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->unkScaleInfo : &drcFontRenderInfo->unkScaleInfo) + (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphScale : &drcFontRenderInfo->glyphScale))
    }
    else {
      charWidth = __GetCharIdx(screen, *string);
      totalWidth = totalWidth + charWidth;

    }
    string = string + 1;
    curByte = *string;
  } while (true);
}

CursorState tvCursorState;
CursorState drcCursorState;

// is the rval a void* or a uint32_t?
void* __GetPixel(_screenTarget screen, int x, int y) {
  // Check this.
  void* buffer = (screen == SCREEN_TARGET_TV ? TVBuffer : DRCBuffer);
  if (x < buffer->width) && (y < buffer->height) {
    void* nextBuf = __GetNextBufferEA(screen);
    return (( y * buffer->pitch + x) * 4 + nextBuf); // pretty sure this isn't right
  }
  return 0;
}

void ScreenPutPixelEx(_screenTarget screen, int x, int y, uint32_t val) {
  uint32_t colour = val;
  void* buffer = (screen == SCREEN_TARGET_TV ? TVBuffer : DRCBuffer);
  if ((x < buffer->width) && (y < buffer->height)) {
    void* nextBuf = __GetNextBufferEA(screen);
    ((y * buffer->pitch + x) * 4 + nextBuf) = colour; // pretty sure this isn't right
  }
  return;
}

//__PutCharCode(_ScreenTarget, unsigned int, int)
void __PutCharCode(_screenTarget screen, uint32_t glyphId) {
 uint32_t colour = (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->colour : &drcFontRenderInfo->colour);
 BOOL bRes = scffnd::ScalableFontEngine::CheckGlyphExist(glyphId);

 if (bRes) {
  ScGlyphMap* map = scffnd::ScalableFontEngine::GetGlyphmap(glyphId, 8);
  (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphmap : &drcFontRenderInfo->glyphmap) = map;
  s32 err = scffnd::ScalableFontEngine::GetError();
  int res = __CheckScFontError(err, "GetGlyphmap");

  if ((res != 0) && ((screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphmap : &drcFontRenderInfo->glyphmap) != (uint*)0x0)) {
   scffnd::ScalableFontEngine::ReleasesGlyph((screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphmap : &drcFontRenderInfo->glyphmap));
   err = scffnd::ScalableFontEngine::GetError();
   res = __CheckScFontError(err, "ReleasesGlyph");

  if (res != 0) {
    ScGlyphMap* glyphmap = (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphmap : &drcFontRenderInfo->glyphmap);
    uint32_t screenY = (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorY : &drcCursorState.cursorY) - glyphmap->idY;
    uint32_t screenX = (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorX : &drcCursorState->cursorX) + glyphmap->idX;
    int index = 0;
    uint curX = screenX;
    if (0 < glyphmap->height * glyphmap->width) {
      do {
        uint glyphAlpha = glyphmap->bits[index];
        if (glyphAlpha != 0) {
          if (glyphAlpa < 0xff) {
            uint32_t pixel = __GetPixel(screen, curX, screenY);
            uint invAlpha = 0xff - glyphAlpha;

            uint32_t blended[0] = 
            ((uint32_t)((unsigned long long)((colour >> 0x18) * glyphAlpha + (pixel >> 0x18) * invAlpha) * 0x80808081ULL >> 0x20) & 0x7f80) << 0x11 | 
            ((uint32_t)((unsigned long long)((colour >> 0x10 & 0xff) * glyphAlpha + (pixel >> 0x10 & 0xff) * invAlpha) * 0x80808081ULL >> 0x20) & 0x7fff80) << 9 |
            ((uint32_t)((unsigned long long)((colour >> 8 & 0xff) * glyphAlpha + (pixel >> 8 & 0xff) * invAlpha) * 0x80808081ULL >> 0x20) &0x7fffff80) << 1 |
            ((colour & 0xff) * glyphAlpha + (pixel &0xff) * invAlpha) / 0xff;

            ScreenPutPixelEx(screen, curX, screenY, blended[0]);

          }
          else {
            blended[0] = (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->colour : &drcFontRenderInfo->colour);
          }
        }
        glyphmap = (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphmap : &drcFontRenderInfo->glyphmap);
        curX++;
        if (glyphmap->width + screenX <= curX) {
          screenY++;
          curX = screenX;
        }
        index++;
    } while (index < glyphmap->height * glyphmap->width);
    }
    int32_t xAdvance = glyphmap->idx) + (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphScale : &drcFontRenderInfo->glyphScale);
    int32_t baseWidth = (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->unk1 : &drcFontRenderInfo->unk1);
    (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorX : &drcCursorState->cursorX) = (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorX : &drcCursorState->cursorX) + xAdvance;
    (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->unk1 : &drcFontRenderInfo->unk1) = baseWidth + xAdvance;
    }
  }
}

return; 
}

}

//__PutChar(_ScreenTarget, unsigned int, int)
void __PutChar(_screenTarget screen, uint32_t charCode) {
  void* mutex = (screen == SCREEN_TARGET_TV) ? &tvMutex : &drcMutex);
  OSLockMutex(&mutex);
  if (charCode != 0xd) {
    if (charCode == 10) {
      uint fontScale = (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->scale : &drcFontRenderInfo->scale);
      uint lineSpacing = (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->misc : &drcFontRenderInfo->misc);
      (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorX : &drcCursorState->cursorX) = (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorBaseX : &drcCursorState->cursorBaseX);
      (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorY : &drcCursorState.cursorY) = (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorY : &drcCursorState->cursorY) + fontScale + lineSpacing;
      OSUnlockMutex(&mutex);
      return;
    }
    if (charCode == 9) {
      // not lovely
      (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorX : &drcCursorState->cursorX) = (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorBaseX : &drcCursorState->cursorBaseX) + ((screen == SCREEN_TARGET_TV ? &tvCursorState->cursorX : &drcCursorState->cursorX) - (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorBaseX : &drcCursorState->cursorBaseX) / (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->unk1 : &drcFontRenderInfo->unk1) + (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphScale : &drcFontRenderInfo->glyphScale) + 4 & 0xfffffffc) * (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->unk1 : &drcFontRenderInfo->unk1) + (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphScale : &drcFontRenderInfo->glyphScale);
      OSUnlockMutex(&mutex);
      return;
    }
    __PutCharCode(screen, charCode);
  }
  OSUnlockMutex(&mutex);
  return;
}

//__PutStr(_ScreenTarget, char const *)
void __PutStr(_screenTarget screen, const char *str) {
  char* pCur = (*str;
  while (*pCur != 0) {
    ScreenUTF8to32(str, uint out32);
    if (out32[0] < 0x1001) {
      if (out32[0] < 0x7f) {
        __PutChar(screen, out32[0]);
        str++;
        pCur = *str;
      }
      else {
        __PutChar(screen, out32[0]);
        str += 2;
        pCur = *str;
      }
    }
    else {
      __PutChar(screen, out32[0]);
      str += 3;
      pCur = *str;
    }
  }
  return;
}

//check this signature
void ScreenPutFontEx(double numCells, double linePos, _screenTarget screen, char* string) {
  double dScaledX = numCells * (float)(screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->unkScaleInfo : &drcFontRenderInfo->unkScaleInfo) + (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->glyphScale : &drcFontRenderInfo->glyphScale);
  float fScaledX = (float)dScaledX;
  (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->unk1 : &drcFontRenderInfo->unk1) = 0;

  if (THRESH <= fScaledX) {
    int32_t effectiveScale = (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->scale : &drcFontRenderInfo->scale) + (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->misc : &drcFontRenderInfo->misc);
    int32_t pixelX = (int)fScaledX;
    (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorX : &drcCursorState->cursorX) = pixelX;
  }

  else {
    pixelX = (int)dScaledX;
    effectiveScale = (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->scale : &drcFontRenderInfo->scale) + (screen == SCREEN_TARGET_TV ? &tvFontRenderInfo->misc : &drcFontRenderInfo->misc);
    (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorX : &drcCursorState->cursorX) = pixelX;
  }

  double dYOffset = linePos * (double)(float)effectiveScale;
  float fYOffset = (float)dYOffset;

  if (fYOffset < THRESH) {
    int32_t iYOffset = (int)dYOffset;
    (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorY : &drcCursorState->cursorY) = iYOffset;
    (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorBaseX : &drcCursorState->cursorBaseX) = pixelX;
    (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorBaseY : &drcCursorState->cursorBaseY) = iYOffset; //unused
    __PutStr(screen, string);
  }
  else {
    iYOffset = (double)(float)fYOffset;
    (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorY : &drcCursorState->cursorY) = iYOffset;
    (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorBaseX : &drcCursorState->cursorBaseX) = pixelX;
    (screen == SCREEN_TARGET_TV ? &tvCursorState->cursorBaseY : &drcCursorState->cursorBaseY) = iYOffset; //unused
    __PutStr(screen, string);
  }
  return;
}

//__GetCurrBufferEA__F13_ScreenTarget
void* __GetCurrBufferEA(_screenTarget screen) {
  // Check this.
  return (screen == SCREEN_TARGET_TV) ? &TVFlipState->curBuffer : &DRCFlipState->curBuffer;
}

void ScreenFlipBuffersEx(_screenTarget screen) {
  // I probably messed up this function badly so this needs to be checked.
  ScreenFlipState *flipState = (screen == SCREEN_TARGET_TV) ? &tvFlipState : &drcFlipState; //less accurate to determine the buffer first but idrc
  void** table = flipState->frameTable;
  uint32_t cycle = flipState->cycleSize;
  uint32_t tmp = flipState->nextIndex + 1U;
  flipState->nextIndex = (uint32_t)(tmp - ((tmp / cycle) *cycle));
  tmp = flipState->curIndex + 1U;
  flipState->curIndex = (uint32_t)(tmp - ((tmp / cycle) *cycle));

  flipState->nextBuffer = *(void**)((uint*)flipState->frameTable + flipState->nextIndex * 4); // I think
  cycle = 0U;
  flipState->curBuffer = *(void**)((uint*)flipState->frameTable + flipState->curIndex * 4);

  void* currBuf = __GetCurrBufferEA(screen);
  DCFlushRange(curBuf, flipState->bufferSize);

  #ifdef NDEBUG
  if (screen = SCREEN_TARGET_TV) {
    void* r3 = __GetCurrBufferEa(SCREEN_TARGET_TV);
    uint32_t val = OSEffectiveToPhysical(r3);
    AVMFlipTVScanBufferEx(1, 1, val);
  }

  if (screen = SCREEN_TARGET_DRC) {
    r3 = __GetCurrBufferEa(SCREEN_TARGET_DRC);
    uint32_t val = OSEffectiveToPhysical(r3);
    AVMFlipDRCScanBufferEx(1, 0, val);
    //supports 2 DRCs!
      if (DRCBuffer.modeValue == 2) {
        r3 = __GetCurrBufferEa(SCREEN_TARGET_DRC);
        val = OSEffectiveToPhysical(r3);
        AVMFlipDRCScanBufferEx(2, 1, val);
      }
    }
  #endif

  #ifdef DEBUG
  if (screen = SCREEN_TARGET_TV) {
    void* r3 = __GetCurrBufferEa(SCREEN_TARGET_TV);
    uint32_t val = OSEffectiveToPhysical(r3);
    uint32_t res = AVMFlipTVScanBufferEx(1, 1, val);
  }

  if (screen = SCREEN_TARGET_DRC) {
    r3 = __GetCurrBufferEa(SCREEN_TARGET_DRC);
    val = OSEffectiveToPhysical(r3);
    res = AVMFlipDRCScanBufferEx(1, 0, val);
    //supports 2 DRCs!
      if (DRCBuffer.modeValue == 2) {
        r3 = __GetCurrBufferEa(SCREEN_TARGET_DRC);
        val = OSEffectiveToPhysical(r3);
        uint32_t drc2Res = AVMFlipDRCScanBufferEx(2, 1, val);
        res = res & drc2Res;
      }
    }
    if (res == 0) {
      OSPanic("screen.cpp",0x1df, "Failed assertion !\"SCREEN: AVM flip scan buffer is failed.\\n\"");
    }
  #endif

return;
}

void ScreenWaitForVsync(void) {
  //absolutely no idea what sets these two globals. They should be thread queues but they cant just be uninitialised?
  if (TVRes == AVM_TV_RESOLUTION_576I) {
    OSSleepThread(&threadq50);
  }
  OSSleepThread(&threadq60);
  return;
}

uint32_t ScreenGetHeight(_screenTarget screen) {
  return (screen == SCREEN_TARGET_TV) ? TVBuffer.height : DRCBuffer.height;
}

//calcLineHeight__F13_ScreenTarget
int calcLineHeight(_screenTarget screen) {
  uint32_t screenHeight = ScreenGetHeight(screen);
  dScaledHeight = (double)screenHeight / 13.5;
  if (THRESH <= dScaledHeight) {
    iScaledHeight = (int)(dScaledHeight - THRESH) + -0x80000000;
  }
  else {
    iScaledHeight = (int)dScaledHeight;
  }
  return iScaledHeight
}

double calcCenterGridY(_screenTarget screen) {
    unsigned int screenHeight = ScreenGetHeight(screen);
    float fHalfHeight = (float)screenHeight * 0.5f;

    unsigned int fontSize = ScreenGetFontSize(screen);
    float fFontSize = (float)fFontSize;

    float fCenterGridY = fHalfHeight / fFontSize;
    instructionSynchronize();
    return (double)fCenterGridY;
}

//calcLineHeightGrid__F13_ScreenTarget
double calcLineHeightGrid(_screenTarget screen) {
    double line = calcLineHeight(screen);
    lineHeight = (double)(float)line;
    uint32_t fontSize = ScreenGetFontSize(screen);
    instructionSynchronize();
    return (double)(float)lineHeight / (double)(float)fontSize;
}