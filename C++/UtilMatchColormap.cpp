///////////////////////////////////////////////////////////////////////////////
// Aurora Imaging Library
// Filename:    UtilMatchColormap.cpp
//
// Description: This example allows you to easily restore a color matching context and
//              interactively display a colormap with the corresponding matched areas.
//              The colormap is provided for a given luminance value which you can
//              interactively change using the keyboard.
//
// © 1992-2026 Zebra Technologies Corp. and/or its affiliates
// All Rights Reserved
///////////////////////////////////////////////////////////////////////////////

#include <AIL.h>  

// Util dimensions to generate display and buffers.
const long COLORMAP_SIZE = 256;
const long COLOR_SAMPLE_SIZE = 32;
const long COLOR_OVERVIEW_MAP_SIZE = 64;
const long DISPLAY_TEXT_SIZE = 20;
const long OVERVIEW_COLMAP_NUMBER = 8;
const long INIT_LUMINANCE_VALUE = 128;

// Functions to generate the colormap images.
void InitHSLColormap(AIL_ID AilHSLColormapID);

AIL_INT GetOverviewColormapOffset(AIL_INT Luminance);

void GenColormap(AIL_ID AilHSLColormap,
                 AIL_ID ColprmapImage,
                 AIL_ID Luminance);

// Utility function and macros.
void RestoreColorContext(AIL_ID AilSystem,
                         AIL_ID &AilColContext,
                         AIL_ID AilDispImage);

#define STRING_LENGTH_MAX 128
#define MosMin(a, b) (((a) < (b)) ? (a) : (b))
#define MosMax(a, b) (((a) > (b)) ? (a) : (b))

// Default color context to load.
#define EXAMPLE_IMAGE_PATH M_IMAGE_PATH AIL_TEXT("FoodInspectionMango/")
static AIL_CONST_TEXT_PTR COLOR_CONTEXT_PATH = EXAMPLE_IMAGE_PATH AIL_TEXT("MangoColor.mcol");

int MosMain(void)
{
   AIL_ID  AilApplication,        // Application identifier.
           AilSystem,             // System identifier.
           AilDispImage,          // Image to display.
           AilOverlay,            // Display overlay buffer.
           AilHSLColormap,        // HSL colormap buffer.
           AilColormapChild,      // Colormap child buffer.
           AilColorResChild,      // Color result child buffer.
           AilColContext,         // Color context.
           AilColResult,          // Color result.
           AilColSample,          // Color sample buffer.
           AilBlobContext,        // Blob context.
           AilBlobResult,         // Blob result buffer.
           AilDisplay;            // Display identifier.

   AIL_INT Luminance = INIT_LUMINANCE_VALUE,
           Offset, SizeX, SizeY,
           NbSamples,
           Index, Ch;

   AIL_TEXT_CHAR Text[STRING_LENGTH_MAX];

   MosPrintf(AIL_TEXT("[EXAMPLE NAME]\n")
             AIL_TEXT("UtilMatchColormap\n\n")
             AIL_TEXT("[SYNOPSIS]\n")
             AIL_TEXT("This example allows you to easily restore a color matching context and\n")
             AIL_TEXT("interactively display a colormap with the corresponding matched areas.\n")
             AIL_TEXT("The colormap is provided for a given luminance value which you can\n")
             AIL_TEXT("interactively change using the keyboard.\n\n"));

   // Allocate objects.
   MappAlloc(M_NULL, M_DEFAULT, &AilApplication);
   MsysAlloc(AilApplication, M_SYSTEM_HOST, M_DEFAULT, M_DEFAULT, &AilSystem);
   MdispAlloc(AilSystem, M_DEFAULT, AIL_TEXT("M_DEFAULT"), M_WINDOWED, &AilDisplay);

   // Allocate the main display buffer.
   SizeX = 2 * COLORMAP_SIZE + 1;
   SizeY = 2 * DISPLAY_TEXT_SIZE + COLOR_SAMPLE_SIZE + COLORMAP_SIZE + 2 * COLOR_OVERVIEW_MAP_SIZE + 3;
   MbufAllocColor(AilSystem, 3, SizeX, SizeY, 8 + M_UNSIGNED, M_IMAGE + M_DISP + M_PROC, &AilDispImage);
   MbufClear(AilDispImage, 0);

   // Allocate main display child buffers.
   MbufChild2d(AilDispImage, 0, COLOR_SAMPLE_SIZE + 2 * DISPLAY_TEXT_SIZE, COLORMAP_SIZE, COLORMAP_SIZE, &AilColormapChild);
   MbufChild2d(AilDispImage, COLORMAP_SIZE + 1, COLOR_SAMPLE_SIZE + 2 * DISPLAY_TEXT_SIZE, COLORMAP_SIZE, COLORMAP_SIZE, &AilColorResChild);

   // Allocate and initialize the HLS buffer used to generate the colormap.
   MbufAllocColor(AilSystem, 3, COLORMAP_SIZE, COLORMAP_SIZE, 8 + M_UNSIGNED, M_IMAGE + M_PLANAR + M_PROC, &AilHSLColormap);
   InitHSLColormap(AilHSLColormap);

   // Allocate a color result buffer.
   McolAllocResult(AilSystem, M_DEFAULT, M_DEFAULT, &AilColResult);

   // Restore color match context and create the color match overview.
   RestoreColorContext(AilSystem, AilColContext, AilDispImage);

   // Inquire the number of color samples.
   McolInquire(AilColContext, M_CONTEXT, M_NUMBER_OF_SAMPLES + M_TYPE_AIL_INT, &NbSamples);

   // Enable the display of overlay and retrieve the overlay buffer.
   MdispSelect(AilDisplay, AilDispImage);
   MdispControl(AilDisplay, M_OVERLAY, M_ENABLE);
   MdispInquire(AilDisplay, M_OVERLAY_ID, &AilOverlay);
   MdispControl(AilDisplay, M_OVERLAY_CLEAR, M_DEFAULT);

   // Add display annotations.
   MgraControl(M_DEFAULT, M_COLOR, M_COLOR_WHITE);
   MgraText(M_DEFAULT, AilDispImage, 0, 2, AIL_TEXT("Context samples average colors:"));
   MgraText(M_DEFAULT, AilDispImage, 0, COLOR_SAMPLE_SIZE + DISPLAY_TEXT_SIZE + 2, AIL_TEXT("Luminance = "));
   
   // Allocate a buffer and blob ressources to display contours of the mathed areas.
   MbufAlloc2d(AilSystem, COLORMAP_SIZE, COLORMAP_SIZE, 8 + M_UNSIGNED, M_IMAGE + M_PROC, &AilColSample);
   MblobAlloc(AilSystem, M_DEFAULT, M_DEFAULT, &AilBlobContext);
   MblobAllocResult(AilSystem, M_DEFAULT, M_DEFAULT, &AilBlobResult);
   MblobControl(AilBlobContext, M_SAVE_RUNS, M_ENABLE);

   // Modify the colormap according to the arrow keys and update it.
   MosPrintf(AIL_TEXT("To interact with the utility, press the:\n"));
   MosPrintf(AIL_TEXT(". Left or Down key, which decreases the luminance value.\n"));
   MosPrintf(AIL_TEXT(". Right or Up key, which increases the luminance value.\n"));
   MosPrintf(AIL_TEXT(". 'N' or 'n' key, which restores a new color matching context.\n"));
   MosPrintf(AIL_TEXT(". Enter, which terminates the program.\n\n"));

   Ch = 0;
   while (Ch != '\r')
      {
      switch (Ch)
         {
         // Left/down arrow: decrease the luminance value.
         case 0x4B:
         case 0x50:
            { Luminance -= 1; break; }

         // Right/up arrow: increase the luminance value.
         case 0x4D:
         case 0x48:
            { Luminance += 1; break; }

         // 'N'/'n' to restore a new color match context.
         case 'N':
         case 'n':
            {
            // Restore a new color match context and create the color match overview.
            McolFree(AilColContext);
            RestoreColorContext(AilSystem, AilColContext, AilDispImage);
            // Inquire the number of color samples.
            McolInquire(AilColContext, M_CONTEXT, M_NUMBER_OF_SAMPLES + M_TYPE_AIL_INT, &NbSamples);
            // Reset the luminance value.
            Luminance = INIT_LUMINANCE_VALUE;
            }
         }

      // Saturate the luminace value and update the displayed value.
      Luminance = MosMin(Luminance, 255);
      Luminance = MosMax(Luminance, 0);

      MgraControl(M_DEFAULT, M_COLOR, M_COLOR_WHITE);
      MosSprintf(Text, STRING_LENGTH_MAX, AIL_TEXT("%d  "), (int)Luminance);
      MgraText(M_DEFAULT, AilDispImage, 100, COLOR_SAMPLE_SIZE + DISPLAY_TEXT_SIZE + 2, Text);

      // Generate the map of colors.
      GenColormap(AilHSLColormap, AilColormapChild, Luminance);

      // Match the colors in the map of colors.
      McolMatch(AilColContext, AilColormapChild, M_DEFAULT, M_NULL, AilColResult, M_DEFAULT);

      // Display the matched color result per pixel. 
      McolDraw(M_DEFAULT, AilColResult, AilColorResChild, M_DRAW_PIXEL_MATCH_USING_COLOR, M_DEFAULT, M_DEFAULT, M_DEFAULT);

      // Display the contours of the matched areas in the colormap.
      MgraControl(M_DEFAULT, M_COLOR, M_COLOR_WHITE);      
      for (Index = 0; Index<NbSamples; Index++)
         {
         MbufClear(AilColSample, 0);
         McolDraw(M_DEFAULT, AilColResult, AilColSample, M_DRAW_PIXEL_MATCH_USING_LABEL, M_DEFAULT, M_SAMPLE_INDEX(Index), M_DEFAULT);
         MblobCalculate(AilBlobContext, AilColSample, M_NULL, AilBlobResult);
         MblobDraw(M_DEFAULT, AilBlobResult, AilColormapChild, M_DRAW_BLOBS_CONTOUR, M_DEFAULT, M_DEFAULT);
         }

      // Update the rectangle in the colormap overview display.
      MgraControl(M_DEFAULT, M_COLOR, M_COLOR_WHITE);
      Offset = GetOverviewColormapOffset(Luminance);
      MdispControl(AilDisplay, M_OVERLAY_CLEAR, M_DEFAULT);
      MgraRect(M_DEFAULT, AilOverlay, 
               Offset, COLOR_SAMPLE_SIZE + 2 * DISPLAY_TEXT_SIZE + COLORMAP_SIZE + 1, 
               Offset + (2 * COLORMAP_SIZE) / OVERVIEW_COLMAP_NUMBER - 1, 
               COLOR_SAMPLE_SIZE + 2 * DISPLAY_TEXT_SIZE + COLORMAP_SIZE + 2 * COLOR_OVERVIEW_MAP_SIZE + 1);

      // If its an arrow key, get the second code.
      if ((Ch = MosGetch()) == 0xE0)
         Ch = MosGetch();
      }

   // Free allocated objects.
   MbufFree(AilColormapChild);
   MbufFree(AilColorResChild);
   MbufFree(AilDispImage);
   MbufFree(AilHSLColormap);
   MbufFree(AilColSample);
   McolFree(AilColContext);
   McolFree(AilColResult);
   MblobFree(AilBlobContext);
   MblobFree(AilBlobResult); 

   MdispFree(AilDisplay);
   MappFreeDefault(AilApplication, AilSystem, M_NULL, M_NULL, M_NULL);

   return 0;
   };


// RestoreColorContext utility function: 
// - to restore and to preprocess a color context.
// - to retrieve and display context color samples.
// - to retrieve and display an overview of the matched colors.
void RestoreColorContext(AIL_ID AilSystem,
                         AIL_ID &AilColContext,
                         AIL_ID AilDispImage)
{
   AIL_ID AilColBuffer,
          AilColResult,
          AilHSLColormap,
          AilUtilChild,
          AilOverviewMap;

   AIL_INT Luminance,
           NbSamples,
           Offset,
           SizePerSample,
           Index;

   AIL_INT Rvalue,
           Gvalue,
           Bvalue;

   AIL_TEXT_CHAR MyChar = ' ';
   MosPrintf(AIL_TEXT("Press 'D' to restore a default context, or\n")
             AIL_TEXT("press another key to select a new context.\n\n"));
   
   // Get the last character.
   MyChar = (AIL_TEXT_CHAR)MosGetch();

   if (MyChar == 'd' || MyChar == 'D')
      {
      McolRestore(COLOR_CONTEXT_PATH, AilSystem, M_DEFAULT, &AilColContext);
      }
   else
      {
      // Restore and preprocess a color match context.
      MosPrintf(AIL_TEXT("Select a new color matching context to restore.\n")
                AIL_TEXT("<Cancel> will restore a default context.\n\n"));

      MappControl(M_ERROR, M_PRINT_DISABLE);
      McolRestore(M_INTERACTIVE, AilSystem, M_DEFAULT, &AilColContext);
      MappControl(M_ERROR, M_PRINT_ENABLE);

      // Restore a default context if needed.
      if (AilColContext == M_NULL)
         McolRestore(COLOR_CONTEXT_PATH, AilSystem, M_DEFAULT, &AilColContext);
      }

   McolControl(AilColContext, M_DEFAULT, M_OUTLIER_DRAW_COLOR, 0);
   McolPreprocess(AilColContext, M_DEFAULT);

   // Display the color context samples average colors.
   McolInquire(AilColContext, M_CONTEXT, M_NUMBER_OF_SAMPLES + M_TYPE_AIL_INT, &NbSamples);
   SizePerSample = (2 * COLORMAP_SIZE) / NbSamples;

   MgraControl(M_DEFAULT, M_COLOR, M_COLOR_BLACK);
   for (Index = 0; Index<NbSamples; Index++)
      {
      McolInquire(AilColContext, M_SAMPLE_INDEX(Index), M_SAMPLE_8BIT_AVERAGE_COLOR_BAND_0 + M_TYPE_AIL_INT, &Rvalue);
      McolInquire(AilColContext, M_SAMPLE_INDEX(Index), M_SAMPLE_8BIT_AVERAGE_COLOR_BAND_1 + M_TYPE_AIL_INT, &Gvalue);
      McolInquire(AilColContext, M_SAMPLE_INDEX(Index), M_SAMPLE_8BIT_AVERAGE_COLOR_BAND_2 + M_TYPE_AIL_INT, &Bvalue);
      MbufChild2d(AilDispImage, Index * SizePerSample, DISPLAY_TEXT_SIZE, SizePerSample, COLOR_SAMPLE_SIZE, &AilUtilChild);
      MbufClear(AilUtilChild, M_RGB888(Rvalue, Gvalue, Bvalue));
      MgraLine(M_DEFAULT, AilDispImage, Index * SizePerSample, DISPLAY_TEXT_SIZE, Index * SizePerSample, DISPLAY_TEXT_SIZE + COLOR_SAMPLE_SIZE);
      MbufFree(AilUtilChild);
      }

   // Generate the overview color and result maps.
   McolAllocResult(AilSystem, M_DEFAULT, M_DEFAULT, &AilColResult);
   MbufAllocColor(AilSystem, 3, 2 * COLORMAP_SIZE + 1, 2 * COLOR_OVERVIEW_MAP_SIZE, 8 + M_UNSIGNED, M_IMAGE + M_PROC, &AilOverviewMap);   
   MbufAllocColor(AilSystem, 3, COLORMAP_SIZE, COLORMAP_SIZE, 8 + M_UNSIGNED, M_IMAGE + M_PLANAR + M_PROC, &AilHSLColormap);
   MbufAllocColor(AilSystem, 3, COLORMAP_SIZE, COLORMAP_SIZE, 8 + M_UNSIGNED, M_IMAGE + M_PROC, &AilColBuffer);
   MbufClear(AilOverviewMap, M_COLOR_BLACK);

   InitHSLColormap(AilHSLColormap);

   for (Index = 0; Index<OVERVIEW_COLMAP_NUMBER; Index++)
      {
      Luminance = (AIL_INT)((Index + 0.5) * 255 / OVERVIEW_COLMAP_NUMBER);
      Offset = GetOverviewColormapOffset(Luminance);

      GenColormap(AilHSLColormap, AilColBuffer, Luminance);

      MbufChild2d(AilOverviewMap, Offset, 0, (2 * COLORMAP_SIZE) / OVERVIEW_COLMAP_NUMBER, COLOR_OVERVIEW_MAP_SIZE, &AilUtilChild);
      MimResize(AilColBuffer, AilUtilChild, M_FILL_DESTINATION, M_FILL_DESTINATION, M_DEFAULT);
      MbufFree(AilUtilChild);

      McolMatch(AilColContext, AilColBuffer, M_DEFAULT, M_NULL, AilColResult, M_DEFAULT);
      McolDraw(M_DEFAULT, AilColResult, AilColBuffer, M_DRAW_PIXEL_MATCH_USING_COLOR, M_DEFAULT, M_DEFAULT, M_DEFAULT);

      MbufChild2d(AilOverviewMap, Offset, COLOR_OVERVIEW_MAP_SIZE, (2 * COLORMAP_SIZE) / OVERVIEW_COLMAP_NUMBER, COLOR_OVERVIEW_MAP_SIZE, &AilUtilChild);
      MimResize(AilColBuffer, AilUtilChild, M_FILL_DESTINATION, M_FILL_DESTINATION, M_DEFAULT);
      MbufFree(AilUtilChild);
      
      MbufCopyColor2d(AilOverviewMap, AilDispImage, M_ALL_BANDS, 0, 0, M_ALL_BANDS, 0, 2 * DISPLAY_TEXT_SIZE + COLOR_SAMPLE_SIZE + COLORMAP_SIZE + 2, 2 * COLORMAP_SIZE + 1, 2 * COLOR_OVERVIEW_MAP_SIZE -1);
      }

   // Release allocated ressources
   MbufFree(AilColBuffer);
   MbufFree(AilHSLColormap);
   MbufFree(AilOverviewMap);
   McolFree(AilColResult);
   };

// InitHSLColormap utility function:
// - to initialize the Hue band with an horizontal linear ramp.
// - to initialize the Saturation band with a vertical linear ramp.
void InitHSLColormap(AIL_ID AilHSLColormapID)
   {
   AIL_INT i, j;
   AIL_UINT8 pData[COLORMAP_SIZE][COLORMAP_SIZE];

   // Fill the Hue band
   for (j = 0; j < COLORMAP_SIZE; j++)
      for (i = 0; i < COLORMAP_SIZE; i++)
         pData[i][j] = (AIL_UINT8)(j);
   MbufPutColor(AilHSLColormapID, M_PLANAR, M_RED, pData);

   // Fill the Saturation band
   for (j = 0; j < COLORMAP_SIZE; j++)
      for (i = 0; i < COLORMAP_SIZE; i++)
         pData[i][j] = (AIL_UINT8)(i);
   MbufPutColor(AilHSLColormapID, M_PLANAR, M_GREEN, pData);
   };

// GenColormap utility function:
// - to generate an RGB colormap for a given Luminance value.
void GenColormap(AIL_ID AilHSLColormap, AIL_ID ColormapImage, AIL_ID Luminance)
   {
   // Clear the Luminance band with the provided value.
   AIL_ID BlueBand;
   MbufChildColor(AilHSLColormap, M_BLUE, &BlueBand);
   MbufClear(BlueBand, (AIL_DOUBLE)Luminance);
   MbufFree(BlueBand);
   // Convert the HSL buffer to RGB.
   MimConvert(AilHSLColormap, ColormapImage, M_HSL_TO_RGB);
   };

// GetOverviewColormapOffset utility function:
// - to retrieve the offset of an overview colormap for a given Luminance.
AIL_INT GetOverviewColormapOffset(AIL_INT Luminance)
   {
   AIL_INT Index = (AIL_INT)(Luminance*OVERVIEW_COLMAP_NUMBER / 256);
   return Index * ((2 * COLORMAP_SIZE) / OVERVIEW_COLMAP_NUMBER);
   };
