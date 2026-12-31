#pragma once

#include "Color.h"
#include "Common.h"
#include "Rect.h"
#include "SexyCoords.h"
#include "SexyVector.h"

namespace Sexy
{
    class TriVertex;
    class RenderEffectDefinition;
    class RenderEffect;
    class D3DObject;
    class SexyMatrix4;
    class SexyVertex;
    class RenderDevice3D;
    class Color;
    class Image;
    class RenderDevice;
    class Font;
    class SexyMatrix3;
    class Transform;

    const int MAX_TEMP_SPANS = 8192;

    struct Edge
    {
        double mX;
        double mDX;
        int i;
        double b;
    };

    class Graphics3D;
    class Graphics;

    struct HRenderContext
    {
        union // TODO: This will have to be updated for 64-bit
        {
            DWORD mHandleDword;
            void* mHandlePtr;
        };

        HRenderContext(DWORD theHandle) { mHandleDword = theHandle; }
    };

    class GraphicsState
    {
    public:
        static Image mStaticImage;
        Image* mDestImage;
        float mTransX;
        float mTransY;
        float mScaleX;
        float mScaleY;
        float mScaleOrigX;
        float mScaleOrigY;
        Rect mClipRect;
        std::vector<Color> mPushedColorVector;
        Color mFinalColor;
        Color mColor;
        Font *mFont;
        int mDrawMode;
        bool mColorizeImages;
        bool mFastStretch;
        bool mWriteColoredString;
        bool mLinearBlend;
        bool mIs3D;

    public:
        void CopyStateFrom(const GraphicsState* theState);

        // TODO: Implement
    };

    typedef std::list<GraphicsState> GraphicsStateList;

    class Graphics : public GraphicsState
    {
    public:
        enum
        {
            DRAWMODE_NORMAL,
            DRAWMODE_ADDITIVE
        };
        RenderDevice* mRenderDevice;
        HRenderContext mRenderContext;
        Graphics3D* mGraphics3D;
        Edge* mPFActiveEdgeList;
        int mPFNumActiveEdges;
        static const Point* mPFPoints;
        int mPFNumVertices;
        GraphicsStateList mStateStack;

    protected:
        static int PFCompareInd(const void* u, const void* v);
        static int PFCompareActive(const void* u, const void* v);
        void PFDelete(int i);
        void PFInsert(int i, int y);

        void InitRenderInfo(const Graphics* theGraphics);

        void CalcFinalColor();

        void SetAsCurrentContext();

        Color GetImageColor();
        // TODO: Implement

        void DrawImageTransformHelper(Image* theImage, const Transform &theTransform, const Rect &theSrcRect, float x, float y, bool useFloat);

    public:
        Graphics(const Graphics& theGraphics);
        Graphics(Image* theDestImage = nullptr);
        virtual ~Graphics();

        void PushState();
        void PopState();

        // TODO: Implement

        void SetFont(Font* theFont);
        Font* GetFont();

        void SetColor(const Color& theColor);
        const Color& GetColor();

        void SetDrawMode(int theDrawMode);
        int GetDrawMode();

        void SetColorizeImages(bool colorizeImages);
        bool GetColorizeImages();

        void SetFastStretch(bool fastStretch);
        bool GetFastStretch();

        void SetLinearBlend(bool linear); // for DrawImageMatrix, DrawImageTransform, etc...
        bool GetLinearBlend();

        void FillRect(int theX, int theY, int theWidth, int theHeight);
        void FillRect(const Rect& theRect);
        void DrawRect(int theX, int theY, int theWidth, int theHeight);
        void DrawRect(const Rect& theRect);
        void ClearRect(int theX, int theY, int theWidth, int theHeight);
        void ClearRect(const Rect& theRect);
        void DrawString(const SexyString& theString, int theX, int theY);

    private:
        bool DrawLineClipHelper(double* theStartX, double* theStartY, double *theEndX, double* theEndY);
    public:
        void DrawLine(int theStartX, int theStartY, int theEndX, int theEndY);
        void PolyFill(const Point *theVertexList, int theNumVertices, bool convex = false);

        void DrawImage(Image* theImage, int theX, int theY);
        void DrawImage(Image* theImage, int theX, int theY, const Rect& theSrcRect);
        void DrawImage(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect);
        void DrawImage(Image* theImage, int theX, int theY, int theStretchedWidth, int theStretchedHeight);
        void DrawImageF(Image* theImage, float theX, float theY);
        void DrawImageF(Image* theImage, float theX, float theY, const Rect& theSrcRect);

        void DrawImageMirror(Image* theImage, int theX, int theY, bool mirror = true);
        void DrawImageMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, bool mirror = true);
        void DrawImageMirror(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, bool mirror = true);

        void DrawImageRotated(Image* theImage, int theX, int theY, double theRot, const Rect *theSrcRect = nullptr);
        void DrawImageRotated(Image* theImage, int theX, int theY, double theRot, int theRotCenterX, int theRotCenterY, const Rect *theSrcRect = nullptr);
        void DrawImageRotatedF(Image* theImage, float theX, float theY, double theRot, const Rect *theSrcRect = nullptr);
        void DrawImageRotatedF(Image* theImage, float theX, float theY, double theRot, float theRotCenterX, float theRotCenterY, const Rect *theSrcRect = nullptr);

        void DrawImageMatrix(Image* theImage, const SexyMatrix3 &theMatrix, float x = 0, float y = 0);
        void DrawImageMatrix(Image* theImage, const SexyMatrix3 &theMatrix, const Rect &theSrcRect, float x = 0, float y = 0);
        void DrawImageTransform(Image* theImage, const Transform &theTransform, float x = 0, float y = 0);
        void DrawImageTransform(Image* theImage, const Transform &theTransform, const Rect &theSrcRect, float x = 0, float y = 0);
        void DrawImageTransformF(Image* theImage, const Transform &theTransform, float x = 0, float y = 0);
        void DrawImageTransformF(Image* theImage, const Transform &theTransform, const Rect &theSrcRect, float x = 0, float y = 0);
        void DrawTriangleTex(Image *theTexture, const SexyVertex2D &v1, const SexyVertex2D &v2, const SexyVertex2D &v3);
        void DrawTrianglesTex(Image *theTexture, const SexyVertex2D theVertices[][3], int theNumTriangles);
        void DrawTrianglesTex(Image *theTexture, const SexyVertex2D theVertices[][3], int theNumTriangles, const Color &theColor, int theDrawMode, float theTransX, float theTransY, bool blend, const Rect *theClipRect);

        void DrawImageCel(Image* theImageStrip, int theX, int theY, int theCel);
        void DrawImageCel(Image* theImageStrip, const Rect& theDestRect, int theCel);
        void DrawImageCel(Image* theImageStrip, int theX, int theY, int theCelCol, int theCelRow);
        void DrawImageCel(Image* theImageStrip, const Rect& theDestRect, int theCelCol, int theCelRow);

        // TODO: Implement

        void ClearClipRect();
        void SetClipRect(int theX, int theY, int theWidth, int theHeight);
        void SetClipRect(const Rect& theRect);
        void ClipRect(int theX, int theY, int theWidth, int theHeight);
        void ClipRect(const Rect& theRect);
        void Translate(int theTransX, int theTransY);
        void TranslateF(float theTransX, float theTransY);

        void SetScale(float theScaleX, float theScaleY, float theOrigX, float theOrigY);

        int StringWidth(const SexyString& theString);
        void DrawImageBox(const Rect& theDest, Image* theComponentImage);
        void DrawImageBox(const Rect& theSrc, const Rect& theDest, Image* theComponentImage);

        int WriteString(const SexyString& theString, int theX, int theY, int theWidth = -1, int theJustification = 0, bool drawString = true, int theOffset = 0, int theLength = -1, int theOldColor = -1);
        int WriteWordWrapped(const Rect& theRect, const SexyString& theLine, int theLineSpacing = -1, int theJustification = -1, int *theMaxWidth = nullptr, int theMaxChars = -1, int* theLastWidth = nullptr);
        int DrawStringColor(const SexyString& theString, int theX, int theY, int theOldColor = -1); //works like DrawString but can have color tags like ^ff0000^.
        int DrawStringWordWrapped(const SexyString& theLine, int theX, int theY, int theWrapWidth = 10000000, int theLineSpacing = -1, int theJustification = -1, int *theMaxWidth = nullptr); //works like DrawString but also word wraps
        int GetWordWrappedHeight(int theWidth, const SexyString& theLine, int theLineSpacing = -1, int *theMaxWidth = nullptr);

        void PushColorMult();
        void PopColorMult();

        const Color& GetFinalColor() { return !mPushedColorVector.empty() ? mFinalColor : mColor; }

        // TODO: Implement

	    bool Is3D() { return mIs3D; }
        Graphics3D* Get3D();
    };

    enum SexyVF
    {
        SexyVF_XYZ = 0x2,
        SexyVF_XYZRHW = 0x4,
        SexyVF_Normal = 0x10,
        SexyVF_Diffuse = 0x40,
        SexyVF_Specular = 0x80,
        SexyVF_Tex1 = 0x100,
        SexyVF_Tex2 = 0x200,
        SexyVF_Tex3 = 0x300,
        SexyVF_Tex4 = 0x400,
        SexyVF_Tex5 = 0x500,
        SexyVF_Tex6 = 0x600,
        SexyVF_Tex7 = 0x700,
        SexyVF_Tex8 = 0x800,
    };

    enum SEXY3DCULL
    {
        SEXY3DCULL_NONE = 1,
        SEXY3DCULL_CW = 2,
        SEXY3DCULL_CCW = 3,
        SEXY3DCULL_FORCE_DWORD = 0x7FFFFFFF,
    };

    class Graphics3D
    {
    public:
        Graphics* mGraphics;
        RenderDevice3D* mRenderDevice;
        HRenderContext mRenderContext;

    public:
        enum EBlendMode
        {
            BLEND_ZERO = 0x1,
            BLEND_ONE = 0x2,
            BLEND_SRCCOLOR = 0x3,
            BLEND_INVSRCCOLOR = 0x4,
            BLEND_SRCALPHA = 0x5,
            BLEND_INVSRCALPHA = 0x6,
            BLEND_DESTCOLOR = 0x9,
            BLEND_INVDESTCOLOR = 0xA,
            BLEND_SRCALPHASAT = 0xB,
            BLEND_DEFAULT = 0xFFFF,
        };

        enum EMaskMode
        {
            MASKMODE_NONE,
            MASKMODE_WRITE_MASKONLY,
            MASKMODE_WRITE_MASKANDCOLOR,
            MASKMODE_TEST_INSIDE,
            MASKMODE_TEST_OUTSIDE,
        };

        enum ECompareFunc
        {
            COMPARE_NEVER = 0x1,
            COMPARE_LESS = 0x2,
            COMPARE_EQUAL = 0x3,
            COMPARE_LESSEQUAL = 0x4,
            COMPARE_GREATER = 0x5,
            COMPARE_NOTEQUAL = 0x6,
            COMPARE_GREATEREQUAL = 0x7,
            COMPARE_ALWAYS = 0x8,
        };

        enum EPrimitiveType
        {
            PT_PointList = 0x1,
            PT_LineList = 0x2,
            PT_LineStrip = 0x3,
            PT_TriangleList = 0x4,
            PT_TriangleStrip = 0x5,
            PT_TriangleFan = 0x6,
        };

        class Camera
        {
        public:
            SexyCoords3 mCoords;
            float mZNear;
            float mZFar;

        public:
            Camera();

            virtual void GetProjectionMatrix(SexyMatrix4* theMatrix) = 0;
            virtual bool IsOrtho() = 0;
            virtual bool IsPerspective() = 0;
            virtual SexyVector3 EyeToScreen(const SexyVector3& theEye) = 0;

            bool LookAt(const SexyVector3& inViewPos, const SexyVector3& inTargetPos, const SexyVector3& inUpVector);

            void SetCoords(const SexyCoords3& theCoords) { mCoords = theCoords; }
            SexyCoords3 GetCoords() { return mCoords; }
        };

        class PerspectiveCamera : public Camera
        {
        public:
            SexyVector3 mProjS;
            float mProjT;

        public:
            PerspectiveCamera();
            void Init(float theFov, float theRatio, float theNear, float theFar);

            // TODO: Implement

            void GetProjectionMatrix(SexyMatrix4 *theMatrix) override;
            bool IsOrtho() override { return false; }
            bool IsPerspective() override { return true;}
            SexyVector3 EyeToScreen(const SexyVector3& theEye) override;
        };

    public:
        Graphics3D(Graphics* theGraphics, RenderDevice3D* theRenderDevice, const HRenderContext& theContext);

        // TODO: Implement
        void ClearColorBuffer(const Color& theColor);

        void ClearMask();
        void SetBackfaceCulling(bool cullClockwise, bool cullCounterClockwise);
        void SetDepthState(ECompareFunc theCompareFunc, bool zEnable);
        void Set3DTransformState(const SexyCoords3& theCoords, const Camera& theCamera);
        void SetTextureLinearFilter(int index, bool linear);
        void SetBlend(EBlendMode blendMode1, EBlendMode blendMode2);
        void SetMasking(EMaskMode maskMode, int n2, float f1, float f2);
        void Render3DObject(D3DObject* theObject, const SexyMatrix4& theMatrix, const Color& theColor, bool useLighting);

        void PushTransform(const SexyMatrix3& transform, bool concatenate = true);
        void PopTransform();
        void PopTransform(SexyMatrix3& transform);

        bool SetTexture(int id, Image* theImage);

        void SetTextureWrap(int, bool);

        void DrawPrimitiveEx(ulong unk1, EPrimitiveType type, const SexyVertex* vertices, int unk2, const Color& color, int unk3, float unk4, float unk5, bool constantFolded = true); // TODO: Figure out folded bool

        RenderEffect* GetEffect(RenderEffectDefinition* def);

        bool SupportsPixelShaders();
    };
}
