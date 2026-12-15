#include "Bej3Button.h"

#include "Graphics.h"

using namespace Sexy;

Bej3ButtonWidget::Bej3ButtonWidget(int theId, ButtonListener *listener) : ButtonWidget(theId, listener)
{
    mAlpha = 1.0f;
}

void Bej3ButtonWidget::DrawAll(ModalFlags *theFlags, Graphics *g)
{
    g->SetColor(Color(255, 255, 255, mAlpha * 255));
    g->PushColorMult();
    WidgetContainer::DrawAll(theFlags, g);
    g->PopColorMult();
}
