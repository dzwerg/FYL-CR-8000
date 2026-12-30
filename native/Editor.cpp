#include "DistrhoUI.hpp"
START_NAMESPACE_DISTRHO
class FYLEditor final : public UI {
public:
  FYLEditor() : UI() {}
};
UI* createUI(){return new FYLEditor;}
END_NAMESPACE_DISTRHO
