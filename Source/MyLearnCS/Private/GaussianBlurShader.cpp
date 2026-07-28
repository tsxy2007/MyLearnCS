#include "GaussianBlurShader.h"

IMPLEMENT_GLOBAL_SHADER(FGaussianBlurHorizCS, "/MyLearnCS/MyGaussianBlur.usf", "MainHorizCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FGaussianBlurVertCS,  "/MyLearnCS/MyGaussianBlur.usf", "MainVertCS",  SF_Compute);
