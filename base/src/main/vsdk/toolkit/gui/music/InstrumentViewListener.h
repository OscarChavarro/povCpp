#ifndef __VSDK_INSTRUMENT_VIEW_LISTENER__
#define __VSDK_INSTRUMENT_VIEW_LISTENER__

/**
Who wants to know what the user chooses in an `InstrumentView`

C++ port of Java's `vsdk.toolkit.gui.music.InstrumentViewListener`.
*/
class InstrumentViewListener
{
  public:
    virtual ~InstrumentViewListener()
    {
    }

    /**
    The user chose an instrument or a part of it
    @param instrument its index in the view, the programs first and then the percussion
    @param element the one of the diagram, or InstrumentView::WHOLE_INSTRUMENT
    */
    virtual void instrumentPartPicked(int instrument, int element) = 0;
};

#endif
