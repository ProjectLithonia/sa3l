#include "global.h"
#include "game/save.h" // LANG_COUNT

extern const u16 kNotifText00Jp[];
extern const u16 kNotifText01Jp[];
extern const u16 kNotifText02Jp[];
extern const u16 kNotifText03Jp[];
extern const u16 kNotifText04Jp[];
extern const u16 kNotifText05Jp[];
extern const u16 kNotifText06Jp[];
extern const u16 kNotifText07Jp[];
extern const u16 kNotifText08Jp[];
extern const u16 kNotifText09Jp[];
extern const u16 kNotifText0AJp[];
extern const u16 kNotifText0BJp[];
extern const u16 kNotifText0CJp[];
extern const u16 kNotifText0DJp[];
extern const u16 kNotifText0EJp[];
extern const u16 kNotifText0FJp[];
extern const u16 kNotifText10Jp[];
extern const u16 kNotifText11Jp[];
extern const u16 kNotifText12Jp[];
extern const u16 kNotifText13Jp[];
extern const u16 kNotifText14Jp[];
extern const u16 kNotifText15Jp[];
extern const u16 kNotifText16Jp[];
extern const u16 kNotifText17Jp[];
extern const u16 kNotifText18Jp[];
extern const u16 kNotifText19Jp[];
extern const u16 kNotifText1AJp[];
extern const u16 kNotifText1BJp[];
extern const u16 kNotifText1CJp[];
extern const u16 kNotifText1DJp[];
extern const u16 kNotifText1EJp[];
extern const u16 kNotifText1FJp[];
extern const u16 kNotifText20Jp[];
extern const u16 kNotifText21Jp[];
extern const u16 kNotifText22Jp[];
extern const u16 kNotifText23Jp[];
extern const u16 kNotifText24Jp[];
extern const u16 kNotifText25Jp[];
extern const u16 kNotifText26Jp[];
extern const u16 kNotifText27Jp[];
extern const u16 kNotifText28Jp[];
extern const u16 kNotifText29Jp[];
extern const u16 kNotifText2AJp[];
extern const u16 kNotifText2BJp[];
extern const u16 kNotifText2CJp[];
extern const u16 kNotifText2DJp[];
extern const u16 kNotifText2EJp[];
extern const u16 kNotifText2FJp[];
extern const u16 kNotifText30Jp[];
extern const u16 kNotifText31Jp[];
extern const u16 kNotifText32Jp[];
extern const u16 kNotifText33Jp[];
extern const u16 kNotifText34Jp[];
extern const u16 kNotifText35Jp[];
extern const u16 kNotifText36Jp[];
extern const u16 kNotifText37Jp[];
extern const u16 kNotifText38Jp[];
extern const u16 kNotifText39Jp[];
extern const u16 kNotifText3AJp[];
extern const u16 kNotifText3BJp[];
extern const u16 kNotifText3CJp[];
extern const u16 kNotifText3DJp[];
extern const u16 kNotifText3EJp[];
extern const u16 kNotifText3FJp[];
extern const u16 kNotifText40Jp[];
extern const u16 kNotifText41Jp[];
extern const u16 kNotifText42Jp[];
extern const u16 kNotifText43Jp[];
extern const u16 kNotifText44Jp[];
extern const u16 kNotifText45Jp[];
extern const u16 kNotifText46Jp[];
extern const u16 kNotifText47Jp[];
extern const u16 kNotifText48Jp[];
extern const u16 kNotifText49Jp[];
extern const u16 kNotifText4AJp[];
extern const u16 kNotifText4BJp[];
extern const u16 kNotifText4CJp[];
extern const u16 kNotifText4DJp[];
extern const u16 kNotifText4EJp[];
extern const u16 kNotifText4FJp[];
extern const u16 kNotifText50Jp[];
extern const u16 kNotifText51Jp[];
extern const u16 kNotifText52Jp[];
extern const u16 kNotifText53Jp[];
extern const u16 kNotifText54Jp[];
extern const u16 kNotifText55Jp[];
extern const u16 kNotifText56Jp[];
extern const u16 kNotifText57Jp[];
extern const u16 kNotifText58Jp[];
extern const u16 kNotifText59Jp[];
extern const u16 kNotifText5AJp[];
extern const u16 kNotifText5BJp[];
extern const u16 kNotifText5CJp[];
extern const u16 kNotifText5DJp[];
extern const u16 kNotifText5EJp[];
extern const u16 kNotifText5FJp[];
extern const u16 kNotifText60Jp[];
extern const u16 kNotifText61Jp[];
extern const u16 kNotifText62Jp[];
extern const u16 kNotifText63Jp[];
extern const u16 kNotifText64Jp[];
extern const u16 kNotifText65Jp[];
extern const u16 kNotifText66Jp[];
extern const u16 kNotifText67Jp[];
extern const u16 kNotifText68Jp[];
extern const u16 kNotifText69Jp[];
extern const u16 kNotifText6AJp[];
extern const u16 kNotifText6BJp[];
extern const u16 kNotifText6CJp[];
extern const u16 kNotifText6DJp[];
extern const u16 kNotifText6EJp[];
extern const u16 kNotifText6FJp[];
extern const u16 kNotifText70Jp[];
extern const u16 kNotifText71Jp[];
extern const u16 kNotifText72Jp[];
extern const u16 kNotifText73Jp[];
extern const u16 kNotifText74Jp[];
extern const u16 kNotifText75Jp[];
extern const u16 kNotifText76Jp[];
extern const u16 kNotifText77Jp[];
extern const u16 kNotifText78Jp[];
extern const u16 kNotifText79Jp[];
extern const u16 kNotifText7AJp[];
extern const u16 kNotifText7BJp[];
extern const u16 kNotifText7CJp[];
extern const u16 kNotifText7DJp[];
extern const u16 kNotifText7EJp[];
extern const u16 kNotifText7FJp[];
extern const u16 kNotifText80Jp[];
extern const u16 kNotifText81Jp[];
extern const u16 kNotifText82Jp[];
extern const u16 kNotifText83Jp[];
extern const u16 kNotifText84Jp[];
extern const u16 kNotifText85Jp[];
extern const u16 kNotifText86Jp[];
extern const u16 kNotifText87Jp[];
extern const u16 kNotifText88Jp[];
extern const u16 kNotifText89Jp[];
extern const u16 kNotifText8AJp[];
extern const u16 kNotifText8BJp[];
extern const u16 kNotifText8CJp[];
extern const u16 kNotifText8DJp[];
extern const u16 kNotifText8EJp[];
extern const u16 kNotifText8FJp[];
extern const u16 kNotifText90Jp[];
extern const u16 kNotifText91Jp[];
extern const u16 kNotifText92Jp[];
extern const u16 kNotifText93Jp[];
extern const u16 kNotifText94Jp[];
extern const u16 kNotifText95Jp[];
extern const u16 kNotifText96Jp[];
extern const u16 kNotifText97Jp[];
extern const u16 kNotifText98Jp[];
extern const u16 kNotifText99Jp[];
extern const u16 kNotifText9AJp[];
extern const u16 kNotifText9BJp[];
extern const u16 kNotifText9CJp[];
extern const u16 kNotifText9DJp[];
extern const u16 kNotifText9EJp[];
extern const u16 kNotifText9FJp[];
extern const u16 kNotifTextA0Jp[];
extern const u16 kNotifTextA1Jp[];
extern const u16 kNotifTextA2Jp[];
extern const u16 kNotifTextA3Jp[];
extern const u16 kNotifTextA4Jp[];
extern const u16 kNotifTextA5Jp[];
extern const u16 kNotifTextA6Jp[];
extern const u16 kNotifTextA7Jp[];
extern const u16 kNotifTextA8Jp[];
extern const u16 kNotifTextA9Jp[];
extern const u16 kNotifTextAAJp[];
extern const u16 kNotifTextABJp[];
extern const u16 kNotifTextACJp[];
extern const u16 kNotifTextADJp[];
extern const u16 kNotifTextAEJp[];
extern const u16 kNotifTextAFJp[];
extern const u16 kNotifTextB0Jp[];
extern const u16 kNotifTextB1Jp[];
extern const u16 kNotifTextB2Jp[];
extern const u16 kNotifTextB3Jp[];
extern const u16 kNotifTextB4Jp[];
extern const u16 kNotifTextB5Jp[];
extern const u16 kNotifTextB6Jp[];
extern const u16 kNotifTextB7Jp[];
extern const u16 kNotifTextB8Jp[];
extern const u16 kNotifTextB9Jp[];
extern const u16 kNotifTextBAJp[];
extern const u16 kNotifTextBBJp[];
extern const u16 kNotifTextBCJp[];
extern const u16 kNotifTextBDJp[];
extern const u16 kNotifTextBEJp[];
extern const u16 kNotifTextBFJp[];
extern const u16 kNotifTextC0Jp[];
extern const u16 kNotifTextC1Jp[];
extern const u16 kNotifTextC2Jp[];
extern const u16 kNotifTextC3Jp[];
extern const u16 kNotifTextC4Jp[];
extern const u16 kNotifTextC5Jp[];
extern const u16 kNotifTextC6Jp[];
extern const u16 kNotifTextC7Jp[];
extern const u16 kNotifTextC8Jp[];
extern const u16 kNotifTextC9Jp[];
extern const u16 kNotifTextCAJp[];
extern const u16 kNotifTextCBJp[];
extern const u16 kNotifTextCCJp[];
extern const u16 kNotifTextCDJp[];
extern const u16 kNotifTextCEJp[];
extern const u16 kNotifTextCFJp[];
extern const u16 kNotifTextD0Jp[];
extern const u16 kNotifTextD1Jp[];
extern const u16 kNotifTextD2Jp[];
extern const u16 kNotifTextD3Jp[];
extern const u16 kNotifTextD4Jp[];
extern const u16 kNotifTextD5Jp[];
extern const u16 kNotifTextD6Jp[];
extern const u16 kNotifTextD7Jp[];
extern const u16 kNotifTextD8Jp[];
extern const u16 kNotifTextD9Jp[];
extern const u16 kNotifTextDAJp[];
extern const u16 kNotifTextDBJp[];
extern const u16 kNotifTextDCJp[];
extern const u16 kNotifTextDDJp[];
extern const u16 kNotifTextDEJp[];
extern const u16 kNotifTextDFJp[];
extern const u16 kNotifTextE0Jp[];
extern const u16 kNotifTextE1Jp[];
extern const u16 kNotifTextE2Jp[];
extern const u16 kNotifTextE3Jp[];
extern const u16 kNotifTextE4Jp[];
extern const u16 kNotifTextE5Jp[];
extern const u16 kNotifTextE6Jp[];
extern const u16 kNotifTextE7Jp[];
extern const u16 kNotifTextE8Jp[];
extern const u16 kNotifTextE9Jp[];
extern const u16 kNotifTextEAJp[];
extern const u16 kNotifTextEBJp[];
extern const u16 kNotifTextECJp[];
extern const u16 kNotifTextEDJp[];
extern const u16 kNotifTextEEJp[];
extern const u16 kNotifTextEFJp[];
extern const u16 kNotifTextF0Jp[];
extern const u16 kNotifTextF1Jp[];
extern const u16 kNotifTextF2Jp[];
extern const u16 kNotifTextF3Jp[];
extern const u16 kNotifTextF4Jp[];
extern const u16 kNotifTextF5Jp[];
extern const u16 kNotifTextF6Jp[];
extern const u16 kNotifTextF7Jp[];
extern const u16 kNotifTextF8Jp[];
extern const u16 kNotifTextF9Jp[];
extern const u16 kNotifTextFAJp[];
extern const u16 kNotifTextFBJp[];
extern const u16 kNotifTextFCJp[];
extern const u16 kNotifTextFDJp[];
extern const u16 kNotifTextFEJp[];
extern const u16 kNotifTextFFJp[];

const u16 *kNotifStringsJa[] = {
    kNotifText00Jp,
    kNotifText01Jp,
    kNotifText02Jp,
    kNotifText03Jp,
    kNotifText04Jp,
    kNotifText05Jp,
    kNotifText06Jp,
    kNotifText07Jp,
    kNotifText08Jp,
    kNotifText09Jp,
    kNotifText0AJp,
    kNotifText0BJp,
    kNotifText0CJp,
    kNotifText0DJp,
    kNotifText0EJp,
    kNotifText0FJp,
    kNotifText10Jp,
    kNotifText11Jp,
    kNotifText12Jp,
    kNotifText13Jp,
    kNotifText14Jp,
    kNotifText15Jp,
    kNotifText16Jp,
    kNotifText17Jp,
    kNotifText18Jp,
    kNotifText19Jp,
    kNotifText1AJp,
    kNotifText1BJp,
    kNotifText1CJp,
    kNotifText1DJp,
    kNotifText1EJp,
    kNotifText1FJp,
    kNotifText20Jp,
    kNotifText21Jp,
    kNotifText22Jp,
    kNotifText23Jp,
    kNotifText24Jp,
    kNotifText25Jp,
    kNotifText26Jp,
    kNotifText27Jp,
    kNotifText28Jp,
    kNotifText29Jp,
    kNotifText2AJp,
    kNotifText2BJp,
    kNotifText2CJp,
    kNotifText2DJp,
    kNotifText2EJp,
    kNotifText2FJp,
    kNotifText30Jp,
    kNotifText31Jp,
    kNotifText32Jp,
    kNotifText33Jp,
    kNotifText34Jp,
    kNotifText35Jp,
    kNotifText36Jp,
    kNotifText37Jp,
    kNotifText38Jp,
    kNotifText39Jp,
    kNotifText3AJp,
    kNotifText3BJp,
    kNotifText3CJp,
    kNotifText3DJp,
    kNotifText3EJp,
    kNotifText3FJp,
    kNotifText40Jp,
    kNotifText41Jp,
    kNotifText42Jp,
    kNotifText43Jp,
    kNotifText44Jp,
    kNotifText45Jp,
    kNotifText46Jp,
    kNotifText47Jp,
    kNotifText48Jp,
    kNotifText49Jp,
    kNotifText4AJp,
    kNotifText4BJp,
    kNotifText4CJp,
    kNotifText4DJp,
    kNotifText4EJp,
    kNotifText4FJp,
    kNotifText50Jp,
    kNotifText51Jp,
    kNotifText52Jp,
    kNotifText53Jp,
    kNotifText54Jp,
    kNotifText55Jp,
    kNotifText56Jp,
    kNotifText57Jp,
    kNotifText58Jp,
    kNotifText59Jp,
    kNotifText5AJp,
    kNotifText5BJp,
    kNotifText5CJp,
    kNotifText5DJp,
    kNotifText5EJp,
    kNotifText5FJp,
    kNotifText60Jp,
    kNotifText61Jp,
    kNotifText62Jp,
    kNotifText63Jp,
    kNotifText64Jp,
    kNotifText65Jp,
    kNotifText66Jp,
    kNotifText67Jp,
    kNotifText68Jp,
    kNotifText69Jp,
    kNotifText6AJp,
    kNotifText6BJp,
    kNotifText6CJp,
    kNotifText6DJp,
    kNotifText6EJp,
    kNotifText6FJp,
    kNotifText70Jp,
    kNotifText71Jp,
    kNotifText72Jp,
    kNotifText73Jp,
    kNotifText74Jp,
    kNotifText75Jp,
    kNotifText76Jp,
    kNotifText77Jp,
    kNotifText78Jp,
    kNotifText79Jp,
    kNotifText7AJp,
    kNotifText7BJp,
    kNotifText7CJp,
    kNotifText7DJp,
    kNotifText7EJp,
    kNotifText7FJp,
    kNotifText80Jp,
    kNotifText81Jp,
    kNotifText82Jp,
    kNotifText83Jp,
    kNotifText84Jp,
    kNotifText85Jp,
    kNotifText86Jp,
    kNotifText87Jp,
    kNotifText88Jp,
    kNotifText89Jp,
    kNotifText8AJp,
    kNotifText8BJp,
    kNotifText8CJp,
    kNotifText8DJp,
    kNotifText8EJp,
    kNotifText8FJp,
    kNotifText90Jp,
    kNotifText91Jp,
    kNotifText92Jp,
    kNotifText93Jp,
    kNotifText94Jp,
    kNotifText95Jp,
    kNotifText96Jp,
    kNotifText97Jp,
    kNotifText98Jp,
    kNotifText99Jp,
    kNotifText9AJp,
    kNotifText9BJp,
    kNotifText9CJp,
    kNotifText9DJp,
    kNotifText9EJp,
    kNotifText9FJp,
    kNotifTextA0Jp,
    kNotifTextA1Jp,
    kNotifTextA2Jp,
    kNotifTextA3Jp,
    kNotifTextA4Jp,
    kNotifTextA5Jp,
    kNotifTextA6Jp,
    kNotifTextA7Jp,
    kNotifTextA8Jp,
    kNotifTextA9Jp,
    kNotifTextAAJp,
    kNotifTextABJp,
    kNotifTextACJp,
    kNotifTextADJp,
    kNotifTextAEJp,
    kNotifTextAFJp,
    kNotifTextB0Jp,
    kNotifTextB1Jp,
    kNotifTextB2Jp,
    kNotifTextB3Jp,
    kNotifTextB4Jp,
    kNotifTextB5Jp,
    kNotifTextB6Jp,
    kNotifTextB7Jp,
    kNotifTextB8Jp,
    kNotifTextB9Jp,
    kNotifTextBAJp,
    kNotifTextBBJp,
    kNotifTextBCJp,
    kNotifTextBDJp,
    kNotifTextBEJp,
    kNotifTextBFJp,
    kNotifTextC0Jp,
    kNotifTextC1Jp,
    kNotifTextC2Jp,
    kNotifTextC3Jp,
    kNotifTextC4Jp,
    kNotifTextC5Jp,
    kNotifTextC6Jp,
    kNotifTextC7Jp,
    kNotifTextC8Jp,
    kNotifTextC9Jp,
    kNotifTextCAJp,
    kNotifTextCBJp,
    kNotifTextCCJp,
    kNotifTextCDJp,
    kNotifTextCEJp,
    kNotifTextCFJp,
    kNotifTextD0Jp,
    kNotifTextD1Jp,
    kNotifTextD2Jp,
    kNotifTextD3Jp,
    kNotifTextD4Jp,
    kNotifTextD5Jp,
    kNotifTextD6Jp,
    kNotifTextD7Jp,
    kNotifTextD8Jp,
    kNotifTextD9Jp,
    kNotifTextDAJp,
    kNotifTextDBJp,
    kNotifTextDCJp,
    kNotifTextDDJp,
    kNotifTextDEJp,
    kNotifTextDFJp,
    kNotifTextE0Jp,
    kNotifTextE1Jp,
    kNotifTextE2Jp,
    kNotifTextE3Jp,
    kNotifTextE4Jp,
    kNotifTextE5Jp,
    kNotifTextE6Jp,
    kNotifTextE7Jp,
    kNotifTextE8Jp,
    kNotifTextE9Jp,
    kNotifTextEAJp,
    kNotifTextEBJp,
    kNotifTextECJp,
    kNotifTextEDJp,
    kNotifTextEEJp,
    kNotifTextEFJp,
    kNotifTextF0Jp,
    kNotifTextF1Jp,
    kNotifTextF2Jp,
    kNotifTextF3Jp,
    kNotifTextF4Jp,
    kNotifTextF5Jp,
    kNotifTextF6Jp,
    kNotifTextF7Jp,
    kNotifTextF8Jp,
    kNotifTextF9Jp,
    kNotifTextFAJp,
    kNotifTextFBJp,
    kNotifTextFCJp,
    kNotifTextFDJp,
    kNotifTextFEJp,
    kNotifTextFFJp,
};

extern const u16 kNotifText00En[];
extern const u16 kNotifText01En[];
extern const u16 kNotifText02En[];
extern const u16 kNotifText03En[];
extern const u16 kNotifText04En[];
extern const u16 kNotifText05En[];
extern const u16 kNotifText06En[];
extern const u16 kNotifText07En[];
extern const u16 kNotifText08En[];
extern const u16 kNotifText09En[];
extern const u16 kNotifText0AEn[];
extern const u16 kNotifText0BEn[];
extern const u16 kNotifText0CEn[];
extern const u16 kNotifText0DEn[];
extern const u16 kNotifText0EEn[];
extern const u16 kNotifText0FEn[];
extern const u16 kNotifText10En[];
extern const u16 kNotifText11En[];
extern const u16 kNotifText12En[];
extern const u16 kNotifText13En[];
extern const u16 kNotifText14En[];
extern const u16 kNotifText15En[];
extern const u16 kNotifText16En[];
extern const u16 kNotifText17En[];
extern const u16 kNotifText18En[];
extern const u16 kNotifText19En[];
extern const u16 kNotifText1AEn[];
extern const u16 kNotifText1BEn[];
extern const u16 kNotifText1CEn[];
extern const u16 kNotifText1DEn[];
extern const u16 kNotifText1EEn[];
extern const u16 kNotifText1FEn[];
extern const u16 kNotifText20En[];
extern const u16 kNotifText21En[];
extern const u16 kNotifText22En[];
extern const u16 kNotifText23En[];
extern const u16 kNotifText24En[];
extern const u16 kNotifText25En[];
extern const u16 kNotifText26En[];
extern const u16 kNotifText27En[];
extern const u16 kNotifText28En[];
extern const u16 kNotifText29En[];
extern const u16 kNotifText2AEn[];
extern const u16 kNotifText2BEn[];
extern const u16 kNotifText2CEn[];
extern const u16 kNotifText2DEn[];
extern const u16 kNotifText2EEn[];
extern const u16 kNotifText2FEn[];
extern const u16 kNotifText30En[];
extern const u16 kNotifText31En[];
extern const u16 kNotifText32En[];
extern const u16 kNotifText33En[];
extern const u16 kNotifText34En[];
extern const u16 kNotifText35En[];
extern const u16 kNotifText36En[];
extern const u16 kNotifText37En[];
extern const u16 kNotifText38En[];
extern const u16 kNotifText39En[];
extern const u16 kNotifText3AEn[];
extern const u16 kNotifText3BEn[];
extern const u16 kNotifText3CEn[];
extern const u16 kNotifText3DEn[];
extern const u16 kNotifText3EEn[];
extern const u16 kNotifText3FEn[];
extern const u16 kNotifText40En[];
extern const u16 kNotifText41En[];
extern const u16 kNotifText42En[];
extern const u16 kNotifText43En[];
extern const u16 kNotifText44En[];
extern const u16 kNotifText45En[];
extern const u16 kNotifText46En[];
extern const u16 kNotifText47En[];
extern const u16 kNotifText48En[];
extern const u16 kNotifText49En[];
extern const u16 kNotifText4AEn[];
extern const u16 kNotifText4BEn[];
extern const u16 kNotifText4CEn[];
extern const u16 kNotifText4DEn[];
extern const u16 kNotifText4EEn[];
extern const u16 kNotifText4FEn[];
extern const u16 kNotifText50En[];
extern const u16 kNotifText51En[];
extern const u16 kNotifText52En[];
extern const u16 kNotifText53En[];
extern const u16 kNotifText54En[];
extern const u16 kNotifText55En[];
extern const u16 kNotifText56En[];
extern const u16 kNotifText57En[];
extern const u16 kNotifText58En[];
extern const u16 kNotifText59En[];
extern const u16 kNotifText5AEn[];
extern const u16 kNotifText5BEn[];
extern const u16 kNotifText5CEn[];
extern const u16 kNotifText5DEn[];
extern const u16 kNotifText5EEn[];
extern const u16 kNotifText5FEn[];
extern const u16 kNotifText60En[];
extern const u16 kNotifText61En[];
extern const u16 kNotifText62En[];
extern const u16 kNotifText63En[];
extern const u16 kNotifText64En[];
extern const u16 kNotifText65En[];
extern const u16 kNotifText66En[];
extern const u16 kNotifText67En[];
extern const u16 kNotifText68En[];
extern const u16 kNotifText69En[];
extern const u16 kNotifText6AEn[];
extern const u16 kNotifText6BEn[];
extern const u16 kNotifText6CEn[];
extern const u16 kNotifText6DEn[];
extern const u16 kNotifText6EEn[];
extern const u16 kNotifText6FEn[];
extern const u16 kNotifText70En[];
extern const u16 kNotifText71En[];
extern const u16 kNotifText72En[];
extern const u16 kNotifText73En[];
extern const u16 kNotifText74En[];
extern const u16 kNotifText75En[];
extern const u16 kNotifText76En[];
extern const u16 kNotifText77En[];
extern const u16 kNotifText78En[];
extern const u16 kNotifText79En[];
extern const u16 kNotifText7AEn[];
extern const u16 kNotifText7BEn[];
extern const u16 kNotifText7CEn[];
extern const u16 kNotifText7DEn[];
extern const u16 kNotifText7EEn[];
extern const u16 kNotifText7FEn[];
extern const u16 kNotifText80En[];
extern const u16 kNotifText81En[];
extern const u16 kNotifText82En[];
extern const u16 kNotifText83En[];
extern const u16 kNotifText84En[];
extern const u16 kNotifText85En[];
extern const u16 kNotifText86En[];
extern const u16 kNotifText87En[];
extern const u16 kNotifText88En[];
extern const u16 kNotifText89En[];
extern const u16 kNotifText8AEn[];
extern const u16 kNotifText8BEn[];
extern const u16 kNotifText8CEn[];
extern const u16 kNotifText8DEn[];
extern const u16 kNotifText8EEn[];
extern const u16 kNotifText8FEn[];
extern const u16 kNotifText90En[];
extern const u16 kNotifText91En[];
extern const u16 kNotifText92En[];
extern const u16 kNotifText93En[];
extern const u16 kNotifText94En[];
extern const u16 kNotifText95En[];
extern const u16 kNotifText96En[];
extern const u16 kNotifText97En[];
extern const u16 kNotifText98En[];
extern const u16 kNotifText99En[];
extern const u16 kNotifText9AEn[];
extern const u16 kNotifText9BEn[];
extern const u16 kNotifText9CEn[];
extern const u16 kNotifText9DEn[];
extern const u16 kNotifText9EEn[];
extern const u16 kNotifText9FEn[];
extern const u16 kNotifTextA0En[];
extern const u16 kNotifTextA1En[];
extern const u16 kNotifTextA2En[];
extern const u16 kNotifTextA3En[];
extern const u16 kNotifTextA4En[];
extern const u16 kNotifTextA5En[];
extern const u16 kNotifTextA6En[];
extern const u16 kNotifTextA7En[];
extern const u16 kNotifTextA8En[];
extern const u16 kNotifTextA9En[];
extern const u16 kNotifTextAAEn[];
extern const u16 kNotifTextABEn[];
extern const u16 kNotifTextACEn[];
extern const u16 kNotifTextADEn[];
extern const u16 kNotifTextAEEn[];
extern const u16 kNotifTextAFEn[];
extern const u16 kNotifTextB0En[];
extern const u16 kNotifTextB1En[];
extern const u16 kNotifTextB2En[];
extern const u16 kNotifTextB3En[];
extern const u16 kNotifTextB4En[];
extern const u16 kNotifTextB5En[];
extern const u16 kNotifTextB6En[];
extern const u16 kNotifTextB7En[];
extern const u16 kNotifTextB8En[];
extern const u16 kNotifTextB9En[];
extern const u16 kNotifTextBAEn[];
extern const u16 kNotifTextBBEn[];
extern const u16 kNotifTextBCEn[];
extern const u16 kNotifTextBDEn[];
extern const u16 kNotifTextBEEn[];
extern const u16 kNotifTextBFEn[];
extern const u16 kNotifTextC0En[];
extern const u16 kNotifTextC1En[];
extern const u16 kNotifTextC2En[];
extern const u16 kNotifTextC3En[];
extern const u16 kNotifTextC4En[];
extern const u16 kNotifTextC5En[];
extern const u16 kNotifTextC6En[];
extern const u16 kNotifTextC7En[];
extern const u16 kNotifTextC8En[];
extern const u16 kNotifTextC9En[];
extern const u16 kNotifTextCAEn[];
extern const u16 kNotifTextCBEn[];
extern const u16 kNotifTextCCEn[];
extern const u16 kNotifTextCDEn[];
extern const u16 kNotifTextCEEn[];
extern const u16 kNotifTextCFEn[];
extern const u16 kNotifTextD0En[];
extern const u16 kNotifTextD1En[];
extern const u16 kNotifTextD2En[];
extern const u16 kNotifTextD3En[];
extern const u16 kNotifTextD4En[];
extern const u16 kNotifTextD5En[];
extern const u16 kNotifTextD6En[];
extern const u16 kNotifTextD7En[];
extern const u16 kNotifTextD8En[];
extern const u16 kNotifTextD9En[];
extern const u16 kNotifTextDAEn[];
extern const u16 kNotifTextDBEn[];
extern const u16 kNotifTextDCEn[];
extern const u16 kNotifTextDDEn[];
extern const u16 kNotifTextDEEn[];
extern const u16 kNotifTextDFEn[];
extern const u16 kNotifTextE0En[];
extern const u16 kNotifTextE1En[];
extern const u16 kNotifTextE2En[];
extern const u16 kNotifTextE3En[];
extern const u16 kNotifTextE4En[];
extern const u16 kNotifTextE5En[];
extern const u16 kNotifTextE6En[];
extern const u16 kNotifTextE7En[];
extern const u16 kNotifTextE8En[];
extern const u16 kNotifTextE9En[];
extern const u16 kNotifTextEAEn[];
extern const u16 kNotifTextEBEn[];
extern const u16 kNotifTextECEn[];
extern const u16 kNotifTextEDEn[];
extern const u16 kNotifTextEEEn[];
extern const u16 kNotifTextEFEn[];
extern const u16 kNotifTextF0En[];
extern const u16 kNotifTextF1En[];
extern const u16 kNotifTextF2En[];
extern const u16 kNotifTextF3En[];
extern const u16 kNotifTextF4En[];
extern const u16 kNotifTextF5En[];
extern const u16 kNotifTextF6En[];
extern const u16 kNotifTextF7En[];
extern const u16 kNotifTextF8En[];
extern const u16 kNotifTextF9En[];
extern const u16 kNotifTextFAEn[];
extern const u16 kNotifTextFBEn[];
extern const u16 kNotifTextFCEn[];
extern const u16 kNotifTextFDEn[];
extern const u16 kNotifTextFEEn[];
extern const u16 kNotifTextFFEn[];

const u16 *kNotifStringsEn[] = {
    kNotifText00En,
    kNotifText01En,
    kNotifText02En,
    kNotifText03En,
    kNotifText04En,
    kNotifText05En,
    kNotifText06En,
    kNotifText07En,
    kNotifText08En,
    kNotifText09En,
    kNotifText0AEn,
    kNotifText0BEn,
    kNotifText0CEn,
    kNotifText0DEn,
    kNotifText0EEn,
    kNotifText0FEn,
    kNotifText10En,
    kNotifText11En,
    kNotifText12En,
    kNotifText13En,
    kNotifText14En,
    kNotifText15En,
    kNotifText16En,
    kNotifText17En,
    kNotifText18En,
    kNotifText19En,
    kNotifText1AEn,
    kNotifText1BEn,
    kNotifText1CEn,
    kNotifText1DEn,
    kNotifText1EEn,
    kNotifText1FEn,
    kNotifText20En,
    kNotifText21En,
    kNotifText22En,
    kNotifText23En,
    kNotifText24En,
    kNotifText25En,
    kNotifText26En,
    kNotifText27En,
    kNotifText28En,
    kNotifText29En,
    kNotifText2AEn,
    kNotifText2BEn,
    kNotifText2CEn,
    kNotifText2DEn,
    kNotifText2EEn,
    kNotifText2FEn,
    kNotifText30En,
    kNotifText31En,
    kNotifText32En,
    kNotifText33En,
    kNotifText34En,
    kNotifText35En,
    kNotifText36En,
    kNotifText37En,
    kNotifText38En,
    kNotifText39En,
    kNotifText3AEn,
    kNotifText3BEn,
    kNotifText3CEn,
    kNotifText3DEn,
    kNotifText3EEn,
    kNotifText3FEn,
    kNotifText40En,
    kNotifText41En,
    kNotifText42En,
    kNotifText43En,
    kNotifText44En,
    kNotifText45En,
    kNotifText46En,
    kNotifText47En,
    kNotifText48En,
    kNotifText49En,
    kNotifText4AEn,
    kNotifText4BEn,
    kNotifText4CEn,
    kNotifText4DEn,
    kNotifText4EEn,
    kNotifText4FEn,
    kNotifText50En,
    kNotifText51En,
    kNotifText52En,
    kNotifText53En,
    kNotifText54En,
    kNotifText55En,
    kNotifText56En,
    kNotifText57En,
    kNotifText58En,
    kNotifText59En,
    kNotifText5AEn,
    kNotifText5BEn,
    kNotifText5CEn,
    kNotifText5DEn,
    kNotifText5EEn,
    kNotifText5FEn,
    kNotifText60En,
    kNotifText61En,
    kNotifText62En,
    kNotifText63En,
    kNotifText64En,
    kNotifText65En,
    kNotifText66En,
    kNotifText67En,
    kNotifText68En,
    kNotifText69En,
    kNotifText6AEn,
    kNotifText6BEn,
    kNotifText6CEn,
    kNotifText6DEn,
    kNotifText6EEn,
    kNotifText6FEn,
    kNotifText70En,
    kNotifText71En,
    kNotifText72En,
    kNotifText73En,
    kNotifText74En,
    kNotifText75En,
    kNotifText76En,
    kNotifText77En,
    kNotifText78En,
    kNotifText79En,
    kNotifText7AEn,
    kNotifText7BEn,
    kNotifText7CEn,
    kNotifText7DEn,
    kNotifText7EEn,
    kNotifText7FEn,
    kNotifText80En,
    kNotifText81En,
    kNotifText82En,
    kNotifText83En,
    kNotifText84En,
    kNotifText85En,
    kNotifText86En,
    kNotifText87En,
    kNotifText88En,
    kNotifText89En,
    kNotifText8AEn,
    kNotifText8BEn,
    kNotifText8CEn,
    kNotifText8DEn,
    kNotifText8EEn,
    kNotifText8FEn,
    kNotifText90En,
    kNotifText91En,
    kNotifText92En,
    kNotifText93En,
    kNotifText94En,
    kNotifText95En,
    kNotifText96En,
    kNotifText97En,
    kNotifText98En,
    kNotifText99En,
    kNotifText9AEn,
    kNotifText9BEn,
    kNotifText9CEn,
    kNotifText9DEn,
    kNotifText9EEn,
    kNotifText9FEn,
    kNotifTextA0En,
    kNotifTextA1En,
    kNotifTextA2En,
    kNotifTextA3En,
    kNotifTextA4En,
    kNotifTextA5En,
    kNotifTextA6En,
    kNotifTextA7En,
    kNotifTextA8En,
    kNotifTextA9En,
    kNotifTextAAEn,
    kNotifTextABEn,
    kNotifTextACEn,
    kNotifTextADEn,
    kNotifTextAEEn,
    kNotifTextAFEn,
    kNotifTextB0En,
    kNotifTextB1En,
    kNotifTextB2En,
    kNotifTextB3En,
    kNotifTextB4En,
    kNotifTextB5En,
    kNotifTextB6En,
    kNotifTextB7En,
    kNotifTextB8En,
    kNotifTextB9En,
    kNotifTextBAEn,
    kNotifTextBBEn,
    kNotifTextBCEn,
    kNotifTextBDEn,
    kNotifTextBEEn,
    kNotifTextBFEn,
    kNotifTextC0En,
    kNotifTextC1En,
    kNotifTextC2En,
    kNotifTextC3En,
    kNotifTextC4En,
    kNotifTextC5En,
    kNotifTextC6En,
    kNotifTextC7En,
    kNotifTextC8En,
    kNotifTextC9En,
    kNotifTextCAEn,
    kNotifTextCBEn,
    kNotifTextCCEn,
    kNotifTextCDEn,
    kNotifTextCEEn,
    kNotifTextCFEn,
    kNotifTextD0En,
    kNotifTextD1En,
    kNotifTextD2En,
    kNotifTextD3En,
    kNotifTextD4En,
    kNotifTextD5En,
    kNotifTextD6En,
    kNotifTextD7En,
    kNotifTextD8En,
    kNotifTextD9En,
    kNotifTextDAEn,
    kNotifTextDBEn,
    kNotifTextDCEn,
    kNotifTextDDEn,
    kNotifTextDEEn,
    kNotifTextDFEn,
    kNotifTextE0En,
    kNotifTextE1En,
    kNotifTextE2En,
    kNotifTextE3En,
    kNotifTextE4En,
    kNotifTextE5En,
    kNotifTextE6En,
    kNotifTextE7En,
    kNotifTextE8En,
    kNotifTextE9En,
    kNotifTextEAEn,
    kNotifTextEBEn,
    kNotifTextECEn,
    kNotifTextEDEn,
    kNotifTextEEEn,
    kNotifTextEFEn,
    kNotifTextF0En,
    kNotifTextF1En,
    kNotifTextF2En,
    kNotifTextF3En,
    kNotifTextF4En,
    kNotifTextF5En,
    kNotifTextF6En,
    kNotifTextF7En,
    kNotifTextF8En,
    kNotifTextF9En,
    kNotifTextFAEn,
    kNotifTextFBEn,
    kNotifTextFCEn,
    kNotifTextFDEn,
    kNotifTextFEEn,
    kNotifTextFFEn,
};

extern const u16 kNotifText00De[];
extern const u16 kNotifText01De[];
extern const u16 kNotifText02De[];
extern const u16 kNotifText03De[];
extern const u16 kNotifText04De[];
extern const u16 kNotifText05De[];
extern const u16 kNotifText06De[];
extern const u16 kNotifText07De[];
extern const u16 kNotifText08De[];
extern const u16 kNotifText09De[];
extern const u16 kNotifText0ADe[];
extern const u16 kNotifText0BDe[];
extern const u16 kNotifText0CDe[];
extern const u16 kNotifText0DDe[];
extern const u16 kNotifText0EDe[];
extern const u16 kNotifText0FDe[];
extern const u16 kNotifText10De[];
extern const u16 kNotifText11De[];
extern const u16 kNotifText12De[];
extern const u16 kNotifText13De[];
extern const u16 kNotifText14De[];
extern const u16 kNotifText15De[];
extern const u16 kNotifText16De[];
extern const u16 kNotifText17De[];
extern const u16 kNotifText18De[];
extern const u16 kNotifText19De[];
extern const u16 kNotifText1ADe[];
extern const u16 kNotifText1BDe[];
extern const u16 kNotifText1CDe[];
extern const u16 kNotifText1DDe[];
extern const u16 kNotifText1EDe[];
extern const u16 kNotifText1FDe[];
extern const u16 kNotifText20De[];
extern const u16 kNotifText21De[];
extern const u16 kNotifText22De[];
extern const u16 kNotifText23De[];
extern const u16 kNotifText24De[];
extern const u16 kNotifText25De[];
extern const u16 kNotifText26De[];
extern const u16 kNotifText27De[];
extern const u16 kNotifText28De[];
extern const u16 kNotifText29De[];
extern const u16 kNotifText2ADe[];
extern const u16 kNotifText2BDe[];
extern const u16 kNotifText2CDe[];
extern const u16 kNotifText2DDe[];
extern const u16 kNotifText2EDe[];
extern const u16 kNotifText2FDe[];
extern const u16 kNotifText30De[];
extern const u16 kNotifText31De[];
extern const u16 kNotifText32De[];
extern const u16 kNotifText33De[];
extern const u16 kNotifText34De[];
extern const u16 kNotifText35De[];
extern const u16 kNotifText36De[];
extern const u16 kNotifText37De[];
extern const u16 kNotifText38De[];
extern const u16 kNotifText39De[];
extern const u16 kNotifText3ADe[];
extern const u16 kNotifText3BDe[];
extern const u16 kNotifText3CDe[];
extern const u16 kNotifText3DDe[];
extern const u16 kNotifText3EDe[];
extern const u16 kNotifText3FDe[];
extern const u16 kNotifText40De[];
extern const u16 kNotifText41De[];
extern const u16 kNotifText42De[];
extern const u16 kNotifText43De[];
extern const u16 kNotifText44De[];
extern const u16 kNotifText45De[];
extern const u16 kNotifText46De[];
extern const u16 kNotifText47De[];
extern const u16 kNotifText48De[];
extern const u16 kNotifText49De[];
extern const u16 kNotifText4ADe[];
extern const u16 kNotifText4BDe[];
extern const u16 kNotifText4CDe[];
extern const u16 kNotifText4DDe[];
extern const u16 kNotifText4EDe[];
extern const u16 kNotifText4FDe[];
extern const u16 kNotifText50De[];
extern const u16 kNotifText51De[];
extern const u16 kNotifText52De[];
extern const u16 kNotifText53De[];
extern const u16 kNotifText54De[];
extern const u16 kNotifText55De[];
extern const u16 kNotifText56De[];
extern const u16 kNotifText57De[];
extern const u16 kNotifText58De[];
extern const u16 kNotifText59De[];
extern const u16 kNotifText5ADe[];
extern const u16 kNotifText5BDe[];
extern const u16 kNotifText5CDe[];
extern const u16 kNotifText5DDe[];
extern const u16 kNotifText5EDe[];
extern const u16 kNotifText5FDe[];
extern const u16 kNotifText60De[];
extern const u16 kNotifText61De[];
extern const u16 kNotifText62De[];
extern const u16 kNotifText63De[];
extern const u16 kNotifText64De[];
extern const u16 kNotifText65De[];
extern const u16 kNotifText66De[];
extern const u16 kNotifText67De[];
extern const u16 kNotifText68De[];
extern const u16 kNotifText69De[];
extern const u16 kNotifText6ADe[];
extern const u16 kNotifText6BDe[];
extern const u16 kNotifText6CDe[];
extern const u16 kNotifText6DDe[];
extern const u16 kNotifText6EDe[];
extern const u16 kNotifText6FDe[];
extern const u16 kNotifText70De[];
extern const u16 kNotifText71De[];
extern const u16 kNotifText72De[];
extern const u16 kNotifText73De[];
extern const u16 kNotifText74De[];
extern const u16 kNotifText75De[];
extern const u16 kNotifText76De[];
extern const u16 kNotifText77De[];
extern const u16 kNotifText78De[];
extern const u16 kNotifText79De[];
extern const u16 kNotifText7ADe[];
extern const u16 kNotifText7BDe[];
extern const u16 kNotifText7CDe[];
extern const u16 kNotifText7DDe[];
extern const u16 kNotifText7EDe[];
extern const u16 kNotifText7FDe[];
extern const u16 kNotifText80De[];
extern const u16 kNotifText81De[];
extern const u16 kNotifText82De[];
extern const u16 kNotifText83De[];
extern const u16 kNotifText84De[];
extern const u16 kNotifText85De[];
extern const u16 kNotifText86De[];
extern const u16 kNotifText87De[];
extern const u16 kNotifText88De[];
extern const u16 kNotifText89De[];
extern const u16 kNotifText8ADe[];
extern const u16 kNotifText8BDe[];
extern const u16 kNotifText8CDe[];
extern const u16 kNotifText8DDe[];
extern const u16 kNotifText8EDe[];
extern const u16 kNotifText8FDe[];
extern const u16 kNotifText90De[];
extern const u16 kNotifText91De[];
extern const u16 kNotifText92De[];
extern const u16 kNotifText93De[];
extern const u16 kNotifText94De[];
extern const u16 kNotifText95De[];
extern const u16 kNotifText96De[];
extern const u16 kNotifText97De[];
extern const u16 kNotifText98De[];
extern const u16 kNotifText99De[];
extern const u16 kNotifText9ADe[];
extern const u16 kNotifText9BDe[];
extern const u16 kNotifText9CDe[];
extern const u16 kNotifText9DDe[];
extern const u16 kNotifText9EDe[];
extern const u16 kNotifText9FDe[];
extern const u16 kNotifTextA0De[];
extern const u16 kNotifTextA1De[];
extern const u16 kNotifTextA2De[];
extern const u16 kNotifTextA3De[];
extern const u16 kNotifTextA4De[];
extern const u16 kNotifTextA5De[];
extern const u16 kNotifTextA6De[];
extern const u16 kNotifTextA7De[];
extern const u16 kNotifTextA8De[];
extern const u16 kNotifTextA9De[];
extern const u16 kNotifTextAADe[];
extern const u16 kNotifTextABDe[];
extern const u16 kNotifTextACDe[];
extern const u16 kNotifTextADDe[];
extern const u16 kNotifTextAEDe[];
extern const u16 kNotifTextAFDe[];
extern const u16 kNotifTextB0De[];
extern const u16 kNotifTextB1De[];
extern const u16 kNotifTextB2De[];
extern const u16 kNotifTextB3De[];
extern const u16 kNotifTextB4De[];
extern const u16 kNotifTextB5De[];
extern const u16 kNotifTextB6De[];
extern const u16 kNotifTextB7De[];
extern const u16 kNotifTextB8De[];
extern const u16 kNotifTextB9De[];
extern const u16 kNotifTextBADe[];
extern const u16 kNotifTextBBDe[];
extern const u16 kNotifTextBCDe[];
extern const u16 kNotifTextBDDe[];
extern const u16 kNotifTextBEDe[];
extern const u16 kNotifTextBFDe[];
extern const u16 kNotifTextC0De[];
extern const u16 kNotifTextC1De[];
extern const u16 kNotifTextC2De[];
extern const u16 kNotifTextC3De[];
extern const u16 kNotifTextC4De[];
extern const u16 kNotifTextC5De[];
extern const u16 kNotifTextC6De[];
extern const u16 kNotifTextC7De[];
extern const u16 kNotifTextC8De[];
extern const u16 kNotifTextC9De[];
extern const u16 kNotifTextCADe[];
extern const u16 kNotifTextCBDe[];
extern const u16 kNotifTextCCDe[];
extern const u16 kNotifTextCDDe[];
extern const u16 kNotifTextCEDe[];
extern const u16 kNotifTextCFDe[];
extern const u16 kNotifTextD0De[];
extern const u16 kNotifTextD1De[];
extern const u16 kNotifTextD2De[];
extern const u16 kNotifTextD3De[];
extern const u16 kNotifTextD4De[];
extern const u16 kNotifTextD5De[];
extern const u16 kNotifTextD6De[];
extern const u16 kNotifTextD7De[];
extern const u16 kNotifTextD8De[];
extern const u16 kNotifTextD9De[];
extern const u16 kNotifTextDADe[];
extern const u16 kNotifTextDBDe[];
extern const u16 kNotifTextDCDe[];
extern const u16 kNotifTextDDDe[];
extern const u16 kNotifTextDEDe[];
extern const u16 kNotifTextDFDe[];
extern const u16 kNotifTextE0De[];
extern const u16 kNotifTextE1De[];
extern const u16 kNotifTextE2De[];
extern const u16 kNotifTextE3De[];
extern const u16 kNotifTextE4De[];
extern const u16 kNotifTextE5De[];
extern const u16 kNotifTextE6De[];
extern const u16 kNotifTextE7De[];
extern const u16 kNotifTextE8De[];
extern const u16 kNotifTextE9De[];
extern const u16 kNotifTextEADe[];
extern const u16 kNotifTextEBDe[];
extern const u16 kNotifTextECDe[];
extern const u16 kNotifTextEDDe[];
extern const u16 kNotifTextEEDe[];
extern const u16 kNotifTextEFDe[];
extern const u16 kNotifTextF0De[];
extern const u16 kNotifTextF1De[];
extern const u16 kNotifTextF2De[];
extern const u16 kNotifTextF3De[];
extern const u16 kNotifTextF4De[];
extern const u16 kNotifTextF5De[];
extern const u16 kNotifTextF6De[];
extern const u16 kNotifTextF7De[];
extern const u16 kNotifTextF8De[];
extern const u16 kNotifTextF9De[];
extern const u16 kNotifTextFADe[];
extern const u16 kNotifTextFBDe[];
extern const u16 kNotifTextFCDe[];
extern const u16 kNotifTextFDDe[];
extern const u16 kNotifTextFEDe[];
extern const u16 kNotifTextFFDe[];

const u16 *kNotifStringsDe[] = {
    kNotifText00De,
    kNotifText01De,
    kNotifText02De,
    kNotifText03De,
    kNotifText04De,
    kNotifText05De,
    kNotifText06De,
    kNotifText07De,
    kNotifText08De,
    kNotifText09De,
    kNotifText0ADe,
    kNotifText0BDe,
    kNotifText0CDe,
    kNotifText0DDe,
    kNotifText0EDe,
    kNotifText0FDe,
    kNotifText10De,
    kNotifText11De,
    kNotifText12De,
    kNotifText13De,
    kNotifText14De,
    kNotifText15De,
    kNotifText16De,
    kNotifText17De,
    kNotifText18De,
    kNotifText19De,
    kNotifText1ADe,
    kNotifText1BDe,
    kNotifText1CDe,
    kNotifText1DDe,
    kNotifText1EDe,
    kNotifText1FDe,
    kNotifText20De,
    kNotifText21De,
    kNotifText22De,
    kNotifText23De,
    kNotifText24De,
    kNotifText25De,
    kNotifText26De,
    kNotifText27De,
    kNotifText28De,
    kNotifText29De,
    kNotifText2ADe,
    kNotifText2BDe,
    kNotifText2CDe,
    kNotifText2DDe,
    kNotifText2EDe,
    kNotifText2FDe,
    kNotifText30De,
    kNotifText31De,
    kNotifText32De,
    kNotifText33De,
    kNotifText34De,
    kNotifText35De,
    kNotifText36De,
    kNotifText37De,
    kNotifText38De,
    kNotifText39De,
    kNotifText3ADe,
    kNotifText3BDe,
    kNotifText3CDe,
    kNotifText3DDe,
    kNotifText3EDe,
    kNotifText3FDe,
    kNotifText40De,
    kNotifText41De,
    kNotifText42De,
    kNotifText43De,
    kNotifText44De,
    kNotifText45De,
    kNotifText46De,
    kNotifText47De,
    kNotifText48De,
    kNotifText49De,
    kNotifText4ADe,
    kNotifText4BDe,
    kNotifText4CDe,
    kNotifText4DDe,
    kNotifText4EDe,
    kNotifText4FDe,
    kNotifText50De,
    kNotifText51De,
    kNotifText52De,
    kNotifText53De,
    kNotifText54De,
    kNotifText55De,
    kNotifText56De,
    kNotifText57De,
    kNotifText58De,
    kNotifText59De,
    kNotifText5ADe,
    kNotifText5BDe,
    kNotifText5CDe,
    kNotifText5DDe,
    kNotifText5EDe,
    kNotifText5FDe,
    kNotifText60De,
    kNotifText61De,
    kNotifText62De,
    kNotifText63De,
    kNotifText64De,
    kNotifText65De,
    kNotifText66De,
    kNotifText67De,
    kNotifText68De,
    kNotifText69De,
    kNotifText6ADe,
    kNotifText6BDe,
    kNotifText6CDe,
    kNotifText6DDe,
    kNotifText6EDe,
    kNotifText6FDe,
    kNotifText70De,
    kNotifText71De,
    kNotifText72De,
    kNotifText73De,
    kNotifText74De,
    kNotifText75De,
    kNotifText76De,
    kNotifText77De,
    kNotifText78De,
    kNotifText79De,
    kNotifText7ADe,
    kNotifText7BDe,
    kNotifText7CDe,
    kNotifText7DDe,
    kNotifText7EDe,
    kNotifText7FDe,
    kNotifText80De,
    kNotifText81De,
    kNotifText82De,
    kNotifText83De,
    kNotifText84De,
    kNotifText85De,
    kNotifText86De,
    kNotifText87De,
    kNotifText88De,
    kNotifText89De,
    kNotifText8ADe,
    kNotifText8BDe,
    kNotifText8CDe,
    kNotifText8DDe,
    kNotifText8EDe,
    kNotifText8FDe,
    kNotifText90De,
    kNotifText91De,
    kNotifText92De,
    kNotifText93De,
    kNotifText94De,
    kNotifText95De,
    kNotifText96De,
    kNotifText97De,
    kNotifText98De,
    kNotifText99De,
    kNotifText9ADe,
    kNotifText9BDe,
    kNotifText9CDe,
    kNotifText9DDe,
    kNotifText9EDe,
    kNotifText9FDe,
    kNotifTextA0De,
    kNotifTextA1De,
    kNotifTextA2De,
    kNotifTextA3De,
    kNotifTextA4De,
    kNotifTextA5De,
    kNotifTextA6De,
    kNotifTextA7De,
    kNotifTextA8De,
    kNotifTextA9De,
    kNotifTextAADe,
    kNotifTextABDe,
    kNotifTextACDe,
    kNotifTextADDe,
    kNotifTextAEDe,
    kNotifTextAFDe,
    kNotifTextB0De,
    kNotifTextB1De,
    kNotifTextB2De,
    kNotifTextB3De,
    kNotifTextB4De,
    kNotifTextB5De,
    kNotifTextB6De,
    kNotifTextB7De,
    kNotifTextB8De,
    kNotifTextB9De,
    kNotifTextBADe,
    kNotifTextBBDe,
    kNotifTextBCDe,
    kNotifTextBDDe,
    kNotifTextBEDe,
    kNotifTextBFDe,
    kNotifTextC0De,
    kNotifTextC1De,
    kNotifTextC2De,
    kNotifTextC3De,
    kNotifTextC4De,
    kNotifTextC5De,
    kNotifTextC6De,
    kNotifTextC7De,
    kNotifTextC8De,
    kNotifTextC9De,
    kNotifTextCADe,
    kNotifTextCBDe,
    kNotifTextCCDe,
    kNotifTextCDDe,
    kNotifTextCEDe,
    kNotifTextCFDe,
    kNotifTextD0De,
    kNotifTextD1De,
    kNotifTextD2De,
    kNotifTextD3De,
    kNotifTextD4De,
    kNotifTextD5De,
    kNotifTextD6De,
    kNotifTextD7De,
    kNotifTextD8De,
    kNotifTextD9De,
    kNotifTextDADe,
    kNotifTextDBDe,
    kNotifTextDCDe,
    kNotifTextDDDe,
    kNotifTextDEDe,
    kNotifTextDFDe,
    kNotifTextE0De,
    kNotifTextE1De,
    kNotifTextE2De,
    kNotifTextE3De,
    kNotifTextE4De,
    kNotifTextE5De,
    kNotifTextE6De,
    kNotifTextE7De,
    kNotifTextE8De,
    kNotifTextE9De,
    kNotifTextEADe,
    kNotifTextEBDe,
    kNotifTextECDe,
    kNotifTextEDDe,
    kNotifTextEEDe,
    kNotifTextEFDe,
    kNotifTextF0De,
    kNotifTextF1De,
    kNotifTextF2De,
    kNotifTextF3De,
    kNotifTextF4De,
    kNotifTextF5De,
    kNotifTextF6De,
    kNotifTextF7De,
    kNotifTextF8De,
    kNotifTextF9De,
    kNotifTextFADe,
    kNotifTextFBDe,
    kNotifTextFCDe,
    kNotifTextFDDe,
    kNotifTextFEDe,
    kNotifTextFFDe,
};

extern const u16 kNotifText00Fr[];
extern const u16 kNotifText01Fr[];
extern const u16 kNotifText02Fr[];
extern const u16 kNotifText03Fr[];
extern const u16 kNotifText04Fr[];
extern const u16 kNotifText05Fr[];
extern const u16 kNotifText06Fr[];
extern const u16 kNotifText07Fr[];
extern const u16 kNotifText08Fr[];
extern const u16 kNotifText09Fr[];
extern const u16 kNotifText0AFr[];
extern const u16 kNotifText0BFr[];
extern const u16 kNotifText0CFr[];
extern const u16 kNotifText0DFr[];
extern const u16 kNotifText0EFr[];
extern const u16 kNotifText0FFr[];
extern const u16 kNotifText10Fr[];
extern const u16 kNotifText11Fr[];
extern const u16 kNotifText12Fr[];
extern const u16 kNotifText13Fr[];
extern const u16 kNotifText14Fr[];
extern const u16 kNotifText15Fr[];
extern const u16 kNotifText16Fr[];
extern const u16 kNotifText17Fr[];
extern const u16 kNotifText18Fr[];
extern const u16 kNotifText19Fr[];
extern const u16 kNotifText1AFr[];
extern const u16 kNotifText1BFr[];
extern const u16 kNotifText1CFr[];
extern const u16 kNotifText1DFr[];
extern const u16 kNotifText1EFr[];
extern const u16 kNotifText1FFr[];
extern const u16 kNotifText20Fr[];
extern const u16 kNotifText21Fr[];
extern const u16 kNotifText22Fr[];
extern const u16 kNotifText23Fr[];
extern const u16 kNotifText24Fr[];
extern const u16 kNotifText25Fr[];
extern const u16 kNotifText26Fr[];
extern const u16 kNotifText27Fr[];
extern const u16 kNotifText28Fr[];
extern const u16 kNotifText29Fr[];
extern const u16 kNotifText2AFr[];
extern const u16 kNotifText2BFr[];
extern const u16 kNotifText2CFr[];
extern const u16 kNotifText2DFr[];
extern const u16 kNotifText2EFr[];
extern const u16 kNotifText2FFr[];
extern const u16 kNotifText30Fr[];
extern const u16 kNotifText31Fr[];
extern const u16 kNotifText32Fr[];
extern const u16 kNotifText33Fr[];
extern const u16 kNotifText34Fr[];
extern const u16 kNotifText35Fr[];
extern const u16 kNotifText36Fr[];
extern const u16 kNotifText37Fr[];
extern const u16 kNotifText38Fr[];
extern const u16 kNotifText39Fr[];
extern const u16 kNotifText3AFr[];
extern const u16 kNotifText3BFr[];
extern const u16 kNotifText3CFr[];
extern const u16 kNotifText3DFr[];
extern const u16 kNotifText3EFr[];
extern const u16 kNotifText3FFr[];
extern const u16 kNotifText40Fr[];
extern const u16 kNotifText41Fr[];
extern const u16 kNotifText42Fr[];
extern const u16 kNotifText43Fr[];
extern const u16 kNotifText44Fr[];
extern const u16 kNotifText45Fr[];
extern const u16 kNotifText46Fr[];
extern const u16 kNotifText47Fr[];
extern const u16 kNotifText48Fr[];
extern const u16 kNotifText49Fr[];
extern const u16 kNotifText4AFr[];
extern const u16 kNotifText4BFr[];
extern const u16 kNotifText4CFr[];
extern const u16 kNotifText4DFr[];
extern const u16 kNotifText4EFr[];
extern const u16 kNotifText4FFr[];
extern const u16 kNotifText50Fr[];
extern const u16 kNotifText51Fr[];
extern const u16 kNotifText52Fr[];
extern const u16 kNotifText53Fr[];
extern const u16 kNotifText54Fr[];
extern const u16 kNotifText55Fr[];
extern const u16 kNotifText56Fr[];
extern const u16 kNotifText57Fr[];
extern const u16 kNotifText58Fr[];
extern const u16 kNotifText59Fr[];
extern const u16 kNotifText5AFr[];
extern const u16 kNotifText5BFr[];
extern const u16 kNotifText5CFr[];
extern const u16 kNotifText5DFr[];
extern const u16 kNotifText5EFr[];
extern const u16 kNotifText5FFr[];
extern const u16 kNotifText60Fr[];
extern const u16 kNotifText61Fr[];
extern const u16 kNotifText62Fr[];
extern const u16 kNotifText63Fr[];
extern const u16 kNotifText64Fr[];
extern const u16 kNotifText65Fr[];
extern const u16 kNotifText66Fr[];
extern const u16 kNotifText67Fr[];
extern const u16 kNotifText68Fr[];
extern const u16 kNotifText69Fr[];
extern const u16 kNotifText6AFr[];
extern const u16 kNotifText6BFr[];
extern const u16 kNotifText6CFr[];
extern const u16 kNotifText6DFr[];
extern const u16 kNotifText6EFr[];
extern const u16 kNotifText6FFr[];
extern const u16 kNotifText70Fr[];
extern const u16 kNotifText71Fr[];
extern const u16 kNotifText72Fr[];
extern const u16 kNotifText73Fr[];
extern const u16 kNotifText74Fr[];
extern const u16 kNotifText75Fr[];
extern const u16 kNotifText76Fr[];
extern const u16 kNotifText77Fr[];
extern const u16 kNotifText78Fr[];
extern const u16 kNotifText79Fr[];
extern const u16 kNotifText7AFr[];
extern const u16 kNotifText7BFr[];
extern const u16 kNotifText7CFr[];
extern const u16 kNotifText7DFr[];
extern const u16 kNotifText7EFr[];
extern const u16 kNotifText7FFr[];
extern const u16 kNotifText80Fr[];
extern const u16 kNotifText81Fr[];
extern const u16 kNotifText82Fr[];
extern const u16 kNotifText83Fr[];
extern const u16 kNotifText84Fr[];
extern const u16 kNotifText85Fr[];
extern const u16 kNotifText86Fr[];
extern const u16 kNotifText87Fr[];
extern const u16 kNotifText88Fr[];
extern const u16 kNotifText89Fr[];
extern const u16 kNotifText8AFr[];
extern const u16 kNotifText8BFr[];
extern const u16 kNotifText8CFr[];
extern const u16 kNotifText8DFr[];
extern const u16 kNotifText8EFr[];
extern const u16 kNotifText8FFr[];
extern const u16 kNotifText90Fr[];
extern const u16 kNotifText91Fr[];
extern const u16 kNotifText92Fr[];
extern const u16 kNotifText93Fr[];
extern const u16 kNotifText94Fr[];
extern const u16 kNotifText95Fr[];
extern const u16 kNotifText96Fr[];
extern const u16 kNotifText97Fr[];
extern const u16 kNotifText98Fr[];
extern const u16 kNotifText99Fr[];
extern const u16 kNotifText9AFr[];
extern const u16 kNotifText9BFr[];
extern const u16 kNotifText9CFr[];
extern const u16 kNotifText9DFr[];
extern const u16 kNotifText9EFr[];
extern const u16 kNotifText9FFr[];
extern const u16 kNotifTextA0Fr[];
extern const u16 kNotifTextA1Fr[];
extern const u16 kNotifTextA2Fr[];
extern const u16 kNotifTextA3Fr[];
extern const u16 kNotifTextA4Fr[];
extern const u16 kNotifTextA5Fr[];
extern const u16 kNotifTextA6Fr[];
extern const u16 kNotifTextA7Fr[];
extern const u16 kNotifTextA8Fr[];
extern const u16 kNotifTextA9Fr[];
extern const u16 kNotifTextAAFr[];
extern const u16 kNotifTextABFr[];
extern const u16 kNotifTextACFr[];
extern const u16 kNotifTextADFr[];
extern const u16 kNotifTextAEFr[];
extern const u16 kNotifTextAFFr[];
extern const u16 kNotifTextB0Fr[];
extern const u16 kNotifTextB1Fr[];
extern const u16 kNotifTextB2Fr[];
extern const u16 kNotifTextB3Fr[];
extern const u16 kNotifTextB4Fr[];
extern const u16 kNotifTextB5Fr[];
extern const u16 kNotifTextB6Fr[];
extern const u16 kNotifTextB7Fr[];
extern const u16 kNotifTextB8Fr[];
extern const u16 kNotifTextB9Fr[];
extern const u16 kNotifTextBAFr[];
extern const u16 kNotifTextBBFr[];
extern const u16 kNotifTextBCFr[];
extern const u16 kNotifTextBDFr[];
extern const u16 kNotifTextBEFr[];
extern const u16 kNotifTextBFFr[];
extern const u16 kNotifTextC0Fr[];
extern const u16 kNotifTextC1Fr[];
extern const u16 kNotifTextC2Fr[];
extern const u16 kNotifTextC3Fr[];
extern const u16 kNotifTextC4Fr[];
extern const u16 kNotifTextC5Fr[];
extern const u16 kNotifTextC6Fr[];
extern const u16 kNotifTextC7Fr[];
extern const u16 kNotifTextC8Fr[];
extern const u16 kNotifTextC9Fr[];
extern const u16 kNotifTextCAFr[];
extern const u16 kNotifTextCBFr[];
extern const u16 kNotifTextCCFr[];
extern const u16 kNotifTextCDFr[];
extern const u16 kNotifTextCEFr[];
extern const u16 kNotifTextCFFr[];
extern const u16 kNotifTextD0Fr[];
extern const u16 kNotifTextD1Fr[];
extern const u16 kNotifTextD2Fr[];
extern const u16 kNotifTextD3Fr[];
extern const u16 kNotifTextD4Fr[];
extern const u16 kNotifTextD5Fr[];
extern const u16 kNotifTextD6Fr[];
extern const u16 kNotifTextD7Fr[];
extern const u16 kNotifTextD8Fr[];
extern const u16 kNotifTextD9Fr[];
extern const u16 kNotifTextDAFr[];
extern const u16 kNotifTextDBFr[];
extern const u16 kNotifTextDCFr[];
extern const u16 kNotifTextDDFr[];
extern const u16 kNotifTextDEFr[];
extern const u16 kNotifTextDFFr[];
extern const u16 kNotifTextE0Fr[];
extern const u16 kNotifTextE1Fr[];
extern const u16 kNotifTextE2Fr[];
extern const u16 kNotifTextE3Fr[];
extern const u16 kNotifTextE4Fr[];
extern const u16 kNotifTextE5Fr[];
extern const u16 kNotifTextE6Fr[];
extern const u16 kNotifTextE7Fr[];
extern const u16 kNotifTextE8Fr[];
extern const u16 kNotifTextE9Fr[];
extern const u16 kNotifTextEAFr[];
extern const u16 kNotifTextEBFr[];
extern const u16 kNotifTextECFr[];
extern const u16 kNotifTextEDFr[];
extern const u16 kNotifTextEEFr[];
extern const u16 kNotifTextEFFr[];
extern const u16 kNotifTextF0Fr[];
extern const u16 kNotifTextF1Fr[];
extern const u16 kNotifTextF2Fr[];
extern const u16 kNotifTextF3Fr[];
extern const u16 kNotifTextF4Fr[];
extern const u16 kNotifTextF5Fr[];
extern const u16 kNotifTextF6Fr[];
extern const u16 kNotifTextF7Fr[];
extern const u16 kNotifTextF8Fr[];
extern const u16 kNotifTextF9Fr[];
extern const u16 kNotifTextFAFr[];
extern const u16 kNotifTextFBFr[];
extern const u16 kNotifTextFCFr[];
extern const u16 kNotifTextFDFr[];
extern const u16 kNotifTextFEFr[];
extern const u16 kNotifTextFFFr[];

const u16 *kNotifStringsFr[] = {
    kNotifText00Fr,
    kNotifText01Fr,
    kNotifText02Fr,
    kNotifText03Fr,
    kNotifText04Fr,
    kNotifText05Fr,
    kNotifText06Fr,
    kNotifText07Fr,
    kNotifText08Fr,
    kNotifText09Fr,
    kNotifText0AFr,
    kNotifText0BFr,
    kNotifText0CFr,
    kNotifText0DFr,
    kNotifText0EFr,
    kNotifText0FFr,
    kNotifText10Fr,
    kNotifText11Fr,
    kNotifText12Fr,
    kNotifText13Fr,
    kNotifText14Fr,
    kNotifText15Fr,
    kNotifText16Fr,
    kNotifText17Fr,
    kNotifText18Fr,
    kNotifText19Fr,
    kNotifText1AFr,
    kNotifText1BFr,
    kNotifText1CFr,
    kNotifText1DFr,
    kNotifText1EFr,
    kNotifText1FFr,
    kNotifText20Fr,
    kNotifText21Fr,
    kNotifText22Fr,
    kNotifText23Fr,
    kNotifText24Fr,
    kNotifText25Fr,
    kNotifText26Fr,
    kNotifText27Fr,
    kNotifText28Fr,
    kNotifText29Fr,
    kNotifText2AFr,
    kNotifText2BFr,
    kNotifText2CFr,
    kNotifText2DFr,
    kNotifText2EFr,
    kNotifText2FFr,
    kNotifText30Fr,
    kNotifText31Fr,
    kNotifText32Fr,
    kNotifText33Fr,
    kNotifText34Fr,
    kNotifText35Fr,
    kNotifText36Fr,
    kNotifText37Fr,
    kNotifText38Fr,
    kNotifText39Fr,
    kNotifText3AFr,
    kNotifText3BFr,
    kNotifText3CFr,
    kNotifText3DFr,
    kNotifText3EFr,
    kNotifText3FFr,
    kNotifText40Fr,
    kNotifText41Fr,
    kNotifText42Fr,
    kNotifText43Fr,
    kNotifText44Fr,
    kNotifText45Fr,
    kNotifText46Fr,
    kNotifText47Fr,
    kNotifText48Fr,
    kNotifText49Fr,
    kNotifText4AFr,
    kNotifText4BFr,
    kNotifText4CFr,
    kNotifText4DFr,
    kNotifText4EFr,
    kNotifText4FFr,
    kNotifText50Fr,
    kNotifText51Fr,
    kNotifText52Fr,
    kNotifText53Fr,
    kNotifText54Fr,
    kNotifText55Fr,
    kNotifText56Fr,
    kNotifText57Fr,
    kNotifText58Fr,
    kNotifText59Fr,
    kNotifText5AFr,
    kNotifText5BFr,
    kNotifText5CFr,
    kNotifText5DFr,
    kNotifText5EFr,
    kNotifText5FFr,
    kNotifText60Fr,
    kNotifText61Fr,
    kNotifText62Fr,
    kNotifText63Fr,
    kNotifText64Fr,
    kNotifText65Fr,
    kNotifText66Fr,
    kNotifText67Fr,
    kNotifText68Fr,
    kNotifText69Fr,
    kNotifText6AFr,
    kNotifText6BFr,
    kNotifText6CFr,
    kNotifText6DFr,
    kNotifText6EFr,
    kNotifText6FFr,
    kNotifText70Fr,
    kNotifText71Fr,
    kNotifText72Fr,
    kNotifText73Fr,
    kNotifText74Fr,
    kNotifText75Fr,
    kNotifText76Fr,
    kNotifText77Fr,
    kNotifText78Fr,
    kNotifText79Fr,
    kNotifText7AFr,
    kNotifText7BFr,
    kNotifText7CFr,
    kNotifText7DFr,
    kNotifText7EFr,
    kNotifText7FFr,
    kNotifText80Fr,
    kNotifText81Fr,
    kNotifText82Fr,
    kNotifText83Fr,
    kNotifText84Fr,
    kNotifText85Fr,
    kNotifText86Fr,
    kNotifText87Fr,
    kNotifText88Fr,
    kNotifText89Fr,
    kNotifText8AFr,
    kNotifText8BFr,
    kNotifText8CFr,
    kNotifText8DFr,
    kNotifText8EFr,
    kNotifText8FFr,
    kNotifText90Fr,
    kNotifText91Fr,
    kNotifText92Fr,
    kNotifText93Fr,
    kNotifText94Fr,
    kNotifText95Fr,
    kNotifText96Fr,
    kNotifText97Fr,
    kNotifText98Fr,
    kNotifText99Fr,
    kNotifText9AFr,
    kNotifText9BFr,
    kNotifText9CFr,
    kNotifText9DFr,
    kNotifText9EFr,
    kNotifText9FFr,
    kNotifTextA0Fr,
    kNotifTextA1Fr,
    kNotifTextA2Fr,
    kNotifTextA3Fr,
    kNotifTextA4Fr,
    kNotifTextA5Fr,
    kNotifTextA6Fr,
    kNotifTextA7Fr,
    kNotifTextA8Fr,
    kNotifTextA9Fr,
    kNotifTextAAFr,
    kNotifTextABFr,
    kNotifTextACFr,
    kNotifTextADFr,
    kNotifTextAEFr,
    kNotifTextAFFr,
    kNotifTextB0Fr,
    kNotifTextB1Fr,
    kNotifTextB2Fr,
    kNotifTextB3Fr,
    kNotifTextB4Fr,
    kNotifTextB5Fr,
    kNotifTextB6Fr,
    kNotifTextB7Fr,
    kNotifTextB8Fr,
    kNotifTextB9Fr,
    kNotifTextBAFr,
    kNotifTextBBFr,
    kNotifTextBCFr,
    kNotifTextBDFr,
    kNotifTextBEFr,
    kNotifTextBFFr,
    kNotifTextC0Fr,
    kNotifTextC1Fr,
    kNotifTextC2Fr,
    kNotifTextC3Fr,
    kNotifTextC4Fr,
    kNotifTextC5Fr,
    kNotifTextC6Fr,
    kNotifTextC7Fr,
    kNotifTextC8Fr,
    kNotifTextC9Fr,
    kNotifTextCAFr,
    kNotifTextCBFr,
    kNotifTextCCFr,
    kNotifTextCDFr,
    kNotifTextCEFr,
    kNotifTextCFFr,
    kNotifTextD0Fr,
    kNotifTextD1Fr,
    kNotifTextD2Fr,
    kNotifTextD3Fr,
    kNotifTextD4Fr,
    kNotifTextD5Fr,
    kNotifTextD6Fr,
    kNotifTextD7Fr,
    kNotifTextD8Fr,
    kNotifTextD9Fr,
    kNotifTextDAFr,
    kNotifTextDBFr,
    kNotifTextDCFr,
    kNotifTextDDFr,
    kNotifTextDEFr,
    kNotifTextDFFr,
    kNotifTextE0Fr,
    kNotifTextE1Fr,
    kNotifTextE2Fr,
    kNotifTextE3Fr,
    kNotifTextE4Fr,
    kNotifTextE5Fr,
    kNotifTextE6Fr,
    kNotifTextE7Fr,
    kNotifTextE8Fr,
    kNotifTextE9Fr,
    kNotifTextEAFr,
    kNotifTextEBFr,
    kNotifTextECFr,
    kNotifTextEDFr,
    kNotifTextEEFr,
    kNotifTextEFFr,
    kNotifTextF0Fr,
    kNotifTextF1Fr,
    kNotifTextF2Fr,
    kNotifTextF3Fr,
    kNotifTextF4Fr,
    kNotifTextF5Fr,
    kNotifTextF6Fr,
    kNotifTextF7Fr,
    kNotifTextF8Fr,
    kNotifTextF9Fr,
    kNotifTextFAFr,
    kNotifTextFBFr,
    kNotifTextFCFr,
    kNotifTextFDFr,
    kNotifTextFEFr,
    kNotifTextFFFr,
};

extern const u16 kNotifText00Es[];
extern const u16 kNotifText01Es[];
extern const u16 kNotifText02Es[];
extern const u16 kNotifText03Es[];
extern const u16 kNotifText04Es[];
extern const u16 kNotifText05Es[];
extern const u16 kNotifText06Es[];
extern const u16 kNotifText07Es[];
extern const u16 kNotifText08Es[];
extern const u16 kNotifText09Es[];
extern const u16 kNotifText0AEs[];
extern const u16 kNotifText0BEs[];
extern const u16 kNotifText0CEs[];
extern const u16 kNotifText0DEs[];
extern const u16 kNotifText0EEs[];
extern const u16 kNotifText0FEs[];
extern const u16 kNotifText10Es[];
extern const u16 kNotifText11Es[];
extern const u16 kNotifText12Es[];
extern const u16 kNotifText13Es[];
extern const u16 kNotifText14Es[];
extern const u16 kNotifText15Es[];
extern const u16 kNotifText16Es[];
extern const u16 kNotifText17Es[];
extern const u16 kNotifText18Es[];
extern const u16 kNotifText19Es[];
extern const u16 kNotifText1AEs[];
extern const u16 kNotifText1BEs[];
extern const u16 kNotifText1CEs[];
extern const u16 kNotifText1DEs[];
extern const u16 kNotifText1EEs[];
extern const u16 kNotifText1FEs[];
extern const u16 kNotifText20Es[];
extern const u16 kNotifText21Es[];
extern const u16 kNotifText22Es[];
extern const u16 kNotifText23Es[];
extern const u16 kNotifText24Es[];
extern const u16 kNotifText25Es[];
extern const u16 kNotifText26Es[];
extern const u16 kNotifText27Es[];
extern const u16 kNotifText28Es[];
extern const u16 kNotifText29Es[];
extern const u16 kNotifText2AEs[];
extern const u16 kNotifText2BEs[];
extern const u16 kNotifText2CEs[];
extern const u16 kNotifText2DEs[];
extern const u16 kNotifText2EEs[];
extern const u16 kNotifText2FEs[];
extern const u16 kNotifText30Es[];
extern const u16 kNotifText31Es[];
extern const u16 kNotifText32Es[];
extern const u16 kNotifText33Es[];
extern const u16 kNotifText34Es[];
extern const u16 kNotifText35Es[];
extern const u16 kNotifText36Es[];
extern const u16 kNotifText37Es[];
extern const u16 kNotifText38Es[];
extern const u16 kNotifText39Es[];
extern const u16 kNotifText3AEs[];
extern const u16 kNotifText3BEs[];
extern const u16 kNotifText3CEs[];
extern const u16 kNotifText3DEs[];
extern const u16 kNotifText3EEs[];
extern const u16 kNotifText3FEs[];
extern const u16 kNotifText40Es[];
extern const u16 kNotifText41Es[];
extern const u16 kNotifText42Es[];
extern const u16 kNotifText43Es[];
extern const u16 kNotifText44Es[];
extern const u16 kNotifText45Es[];
extern const u16 kNotifText46Es[];
extern const u16 kNotifText47Es[];
extern const u16 kNotifText48Es[];
extern const u16 kNotifText49Es[];
extern const u16 kNotifText4AEs[];
extern const u16 kNotifText4BEs[];
extern const u16 kNotifText4CEs[];
extern const u16 kNotifText4DEs[];
extern const u16 kNotifText4EEs[];
extern const u16 kNotifText4FEs[];
extern const u16 kNotifText50Es[];
extern const u16 kNotifText51Es[];
extern const u16 kNotifText52Es[];
extern const u16 kNotifText53Es[];
extern const u16 kNotifText54Es[];
extern const u16 kNotifText55Es[];
extern const u16 kNotifText56Es[];
extern const u16 kNotifText57Es[];
extern const u16 kNotifText58Es[];
extern const u16 kNotifText59Es[];
extern const u16 kNotifText5AEs[];
extern const u16 kNotifText5BEs[];
extern const u16 kNotifText5CEs[];
extern const u16 kNotifText5DEs[];
extern const u16 kNotifText5EEs[];
extern const u16 kNotifText5FEs[];
extern const u16 kNotifText60Es[];
extern const u16 kNotifText61Es[];
extern const u16 kNotifText62Es[];
extern const u16 kNotifText63Es[];
extern const u16 kNotifText64Es[];
extern const u16 kNotifText65Es[];
extern const u16 kNotifText66Es[];
extern const u16 kNotifText67Es[];
extern const u16 kNotifText68Es[];
extern const u16 kNotifText69Es[];
extern const u16 kNotifText6AEs[];
extern const u16 kNotifText6BEs[];
extern const u16 kNotifText6CEs[];
extern const u16 kNotifText6DEs[];
extern const u16 kNotifText6EEs[];
extern const u16 kNotifText6FEs[];
extern const u16 kNotifText70Es[];
extern const u16 kNotifText71Es[];
extern const u16 kNotifText72Es[];
extern const u16 kNotifText73Es[];
extern const u16 kNotifText74Es[];
extern const u16 kNotifText75Es[];
extern const u16 kNotifText76Es[];
extern const u16 kNotifText77Es[];
extern const u16 kNotifText78Es[];
extern const u16 kNotifText79Es[];
extern const u16 kNotifText7AEs[];
extern const u16 kNotifText7BEs[];
extern const u16 kNotifText7CEs[];
extern const u16 kNotifText7DEs[];
extern const u16 kNotifText7EEs[];
extern const u16 kNotifText7FEs[];
extern const u16 kNotifText80Es[];
extern const u16 kNotifText81Es[];
extern const u16 kNotifText82Es[];
extern const u16 kNotifText83Es[];
extern const u16 kNotifText84Es[];
extern const u16 kNotifText85Es[];
extern const u16 kNotifText86Es[];
extern const u16 kNotifText87Es[];
extern const u16 kNotifText88Es[];
extern const u16 kNotifText89Es[];
extern const u16 kNotifText8AEs[];
extern const u16 kNotifText8BEs[];
extern const u16 kNotifText8CEs[];
extern const u16 kNotifText8DEs[];
extern const u16 kNotifText8EEs[];
extern const u16 kNotifText8FEs[];
extern const u16 kNotifText90Es[];
extern const u16 kNotifText91Es[];
extern const u16 kNotifText92Es[];
extern const u16 kNotifText93Es[];
extern const u16 kNotifText94Es[];
extern const u16 kNotifText95Es[];
extern const u16 kNotifText96Es[];
extern const u16 kNotifText97Es[];
extern const u16 kNotifText98Es[];
extern const u16 kNotifText99Es[];
extern const u16 kNotifText9AEs[];
extern const u16 kNotifText9BEs[];
extern const u16 kNotifText9CEs[];
extern const u16 kNotifText9DEs[];
extern const u16 kNotifText9EEs[];
extern const u16 kNotifText9FEs[];
extern const u16 kNotifTextA0Es[];
extern const u16 kNotifTextA1Es[];
extern const u16 kNotifTextA2Es[];
extern const u16 kNotifTextA3Es[];
extern const u16 kNotifTextA4Es[];
extern const u16 kNotifTextA5Es[];
extern const u16 kNotifTextA6Es[];
extern const u16 kNotifTextA7Es[];
extern const u16 kNotifTextA8Es[];
extern const u16 kNotifTextA9Es[];
extern const u16 kNotifTextAAEs[];
extern const u16 kNotifTextABEs[];
extern const u16 kNotifTextACEs[];
extern const u16 kNotifTextADEs[];
extern const u16 kNotifTextAEEs[];
extern const u16 kNotifTextAFEs[];
extern const u16 kNotifTextB0Es[];
extern const u16 kNotifTextB1Es[];
extern const u16 kNotifTextB2Es[];
extern const u16 kNotifTextB3Es[];
extern const u16 kNotifTextB4Es[];
extern const u16 kNotifTextB5Es[];
extern const u16 kNotifTextB6Es[];
extern const u16 kNotifTextB7Es[];
extern const u16 kNotifTextB8Es[];
extern const u16 kNotifTextB9Es[];
extern const u16 kNotifTextBAEs[];
extern const u16 kNotifTextBBEs[];
extern const u16 kNotifTextBCEs[];
extern const u16 kNotifTextBDEs[];
extern const u16 kNotifTextBEEs[];
extern const u16 kNotifTextBFEs[];
extern const u16 kNotifTextC0Es[];
extern const u16 kNotifTextC1Es[];
extern const u16 kNotifTextC2Es[];
extern const u16 kNotifTextC3Es[];
extern const u16 kNotifTextC4Es[];
extern const u16 kNotifTextC5Es[];
extern const u16 kNotifTextC6Es[];
extern const u16 kNotifTextC7Es[];
extern const u16 kNotifTextC8Es[];
extern const u16 kNotifTextC9Es[];
extern const u16 kNotifTextCAEs[];
extern const u16 kNotifTextCBEs[];
extern const u16 kNotifTextCCEs[];
extern const u16 kNotifTextCDEs[];
extern const u16 kNotifTextCEEs[];
extern const u16 kNotifTextCFEs[];
extern const u16 kNotifTextD0Es[];
extern const u16 kNotifTextD1Es[];
extern const u16 kNotifTextD2Es[];
extern const u16 kNotifTextD3Es[];
extern const u16 kNotifTextD4Es[];
extern const u16 kNotifTextD5Es[];
extern const u16 kNotifTextD6Es[];
extern const u16 kNotifTextD7Es[];
extern const u16 kNotifTextD8Es[];
extern const u16 kNotifTextD9Es[];
extern const u16 kNotifTextDAEs[];
extern const u16 kNotifTextDBEs[];
extern const u16 kNotifTextDCEs[];
extern const u16 kNotifTextDDEs[];
extern const u16 kNotifTextDEEs[];
extern const u16 kNotifTextDFEs[];
extern const u16 kNotifTextE0Es[];
extern const u16 kNotifTextE1Es[];
extern const u16 kNotifTextE2Es[];
extern const u16 kNotifTextE3Es[];
extern const u16 kNotifTextE4Es[];
extern const u16 kNotifTextE5Es[];
extern const u16 kNotifTextE6Es[];
extern const u16 kNotifTextE7Es[];
extern const u16 kNotifTextE8Es[];
extern const u16 kNotifTextE9Es[];
extern const u16 kNotifTextEAEs[];
extern const u16 kNotifTextEBEs[];
extern const u16 kNotifTextECEs[];
extern const u16 kNotifTextEDEs[];
extern const u16 kNotifTextEEEs[];
extern const u16 kNotifTextEFEs[];
extern const u16 kNotifTextF0Es[];
extern const u16 kNotifTextF1Es[];
extern const u16 kNotifTextF2Es[];
extern const u16 kNotifTextF3Es[];
extern const u16 kNotifTextF4Es[];
extern const u16 kNotifTextF5Es[];
extern const u16 kNotifTextF6Es[];
extern const u16 kNotifTextF7Es[];
extern const u16 kNotifTextF8Es[];
extern const u16 kNotifTextF9Es[];
extern const u16 kNotifTextFAEs[];
extern const u16 kNotifTextFBEs[];
extern const u16 kNotifTextFCEs[];
extern const u16 kNotifTextFDEs[];
extern const u16 kNotifTextFEEs[];
extern const u16 kNotifTextFFEs[];

const u16 *kNotifStringsEs[] = {
    kNotifText00Es,
    kNotifText01Es,
    kNotifText02Es,
    kNotifText03Es,
    kNotifText04Es,
    kNotifText05Es,
    kNotifText06Es,
    kNotifText07Es,
    kNotifText08Es,
    kNotifText09Es,
    kNotifText0AEs,
    kNotifText0BEs,
    kNotifText0CEs,
    kNotifText0DEs,
    kNotifText0EEs,
    kNotifText0FEs,
    kNotifText10Es,
    kNotifText11Es,
    kNotifText12Es,
    kNotifText13Es,
    kNotifText14Es,
    kNotifText15Es,
    kNotifText16Es,
    kNotifText17Es,
    kNotifText18Es,
    kNotifText19Es,
    kNotifText1AEs,
    kNotifText1BEs,
    kNotifText1CEs,
    kNotifText1DEs,
    kNotifText1EEs,
    kNotifText1FEs,
    kNotifText20Es,
    kNotifText21Es,
    kNotifText22Es,
    kNotifText23Es,
    kNotifText24Es,
    kNotifText25Es,
    kNotifText26Es,
    kNotifText27Es,
    kNotifText28Es,
    kNotifText29Es,
    kNotifText2AEs,
    kNotifText2BEs,
    kNotifText2CEs,
    kNotifText2DEs,
    kNotifText2EEs,
    kNotifText2FEs,
    kNotifText30Es,
    kNotifText31Es,
    kNotifText32Es,
    kNotifText33Es,
    kNotifText34Es,
    kNotifText35Es,
    kNotifText36Es,
    kNotifText37Es,
    kNotifText38Es,
    kNotifText39Es,
    kNotifText3AEs,
    kNotifText3BEs,
    kNotifText3CEs,
    kNotifText3DEs,
    kNotifText3EEs,
    kNotifText3FEs,
    kNotifText40Es,
    kNotifText41Es,
    kNotifText42Es,
    kNotifText43Es,
    kNotifText44Es,
    kNotifText45Es,
    kNotifText46Es,
    kNotifText47Es,
    kNotifText48Es,
    kNotifText49Es,
    kNotifText4AEs,
    kNotifText4BEs,
    kNotifText4CEs,
    kNotifText4DEs,
    kNotifText4EEs,
    kNotifText4FEs,
    kNotifText50Es,
    kNotifText51Es,
    kNotifText52Es,
    kNotifText53Es,
    kNotifText54Es,
    kNotifText55Es,
    kNotifText56Es,
    kNotifText57Es,
    kNotifText58Es,
    kNotifText59Es,
    kNotifText5AEs,
    kNotifText5BEs,
    kNotifText5CEs,
    kNotifText5DEs,
    kNotifText5EEs,
    kNotifText5FEs,
    kNotifText60Es,
    kNotifText61Es,
    kNotifText62Es,
    kNotifText63Es,
    kNotifText64Es,
    kNotifText65Es,
    kNotifText66Es,
    kNotifText67Es,
    kNotifText68Es,
    kNotifText69Es,
    kNotifText6AEs,
    kNotifText6BEs,
    kNotifText6CEs,
    kNotifText6DEs,
    kNotifText6EEs,
    kNotifText6FEs,
    kNotifText70Es,
    kNotifText71Es,
    kNotifText72Es,
    kNotifText73Es,
    kNotifText74Es,
    kNotifText75Es,
    kNotifText76Es,
    kNotifText77Es,
    kNotifText78Es,
    kNotifText79Es,
    kNotifText7AEs,
    kNotifText7BEs,
    kNotifText7CEs,
    kNotifText7DEs,
    kNotifText7EEs,
    kNotifText7FEs,
    kNotifText80Es,
    kNotifText81Es,
    kNotifText82Es,
    kNotifText83Es,
    kNotifText84Es,
    kNotifText85Es,
    kNotifText86Es,
    kNotifText87Es,
    kNotifText88Es,
    kNotifText89Es,
    kNotifText8AEs,
    kNotifText8BEs,
    kNotifText8CEs,
    kNotifText8DEs,
    kNotifText8EEs,
    kNotifText8FEs,
    kNotifText90Es,
    kNotifText91Es,
    kNotifText92Es,
    kNotifText93Es,
    kNotifText94Es,
    kNotifText95Es,
    kNotifText96Es,
    kNotifText97Es,
    kNotifText98Es,
    kNotifText99Es,
    kNotifText9AEs,
    kNotifText9BEs,
    kNotifText9CEs,
    kNotifText9DEs,
    kNotifText9EEs,
    kNotifText9FEs,
    kNotifTextA0Es,
    kNotifTextA1Es,
    kNotifTextA2Es,
    kNotifTextA3Es,
    kNotifTextA4Es,
    kNotifTextA5Es,
    kNotifTextA6Es,
    kNotifTextA7Es,
    kNotifTextA8Es,
    kNotifTextA9Es,
    kNotifTextAAEs,
    kNotifTextABEs,
    kNotifTextACEs,
    kNotifTextADEs,
    kNotifTextAEEs,
    kNotifTextAFEs,
    kNotifTextB0Es,
    kNotifTextB1Es,
    kNotifTextB2Es,
    kNotifTextB3Es,
    kNotifTextB4Es,
    kNotifTextB5Es,
    kNotifTextB6Es,
    kNotifTextB7Es,
    kNotifTextB8Es,
    kNotifTextB9Es,
    kNotifTextBAEs,
    kNotifTextBBEs,
    kNotifTextBCEs,
    kNotifTextBDEs,
    kNotifTextBEEs,
    kNotifTextBFEs,
    kNotifTextC0Es,
    kNotifTextC1Es,
    kNotifTextC2Es,
    kNotifTextC3Es,
    kNotifTextC4Es,
    kNotifTextC5Es,
    kNotifTextC6Es,
    kNotifTextC7Es,
    kNotifTextC8Es,
    kNotifTextC9Es,
    kNotifTextCAEs,
    kNotifTextCBEs,
    kNotifTextCCEs,
    kNotifTextCDEs,
    kNotifTextCEEs,
    kNotifTextCFEs,
    kNotifTextD0Es,
    kNotifTextD1Es,
    kNotifTextD2Es,
    kNotifTextD3Es,
    kNotifTextD4Es,
    kNotifTextD5Es,
    kNotifTextD6Es,
    kNotifTextD7Es,
    kNotifTextD8Es,
    kNotifTextD9Es,
    kNotifTextDAEs,
    kNotifTextDBEs,
    kNotifTextDCEs,
    kNotifTextDDEs,
    kNotifTextDEEs,
    kNotifTextDFEs,
    kNotifTextE0Es,
    kNotifTextE1Es,
    kNotifTextE2Es,
    kNotifTextE3Es,
    kNotifTextE4Es,
    kNotifTextE5Es,
    kNotifTextE6Es,
    kNotifTextE7Es,
    kNotifTextE8Es,
    kNotifTextE9Es,
    kNotifTextEAEs,
    kNotifTextEBEs,
    kNotifTextECEs,
    kNotifTextEDEs,
    kNotifTextEEEs,
    kNotifTextEFEs,
    kNotifTextF0Es,
    kNotifTextF1Es,
    kNotifTextF2Es,
    kNotifTextF3Es,
    kNotifTextF4Es,
    kNotifTextF5Es,
    kNotifTextF6Es,
    kNotifTextF7Es,
    kNotifTextF8Es,
    kNotifTextF9Es,
    kNotifTextFAEs,
    kNotifTextFBEs,
    kNotifTextFCEs,
    kNotifTextFDEs,
    kNotifTextFEEs,
    kNotifTextFFEs,
};

extern const u16 kNotifText00It[];
extern const u16 kNotifText01It[];
extern const u16 kNotifText02It[];
extern const u16 kNotifText03It[];
extern const u16 kNotifText04It[];
extern const u16 kNotifText05It[];
extern const u16 kNotifText06It[];
extern const u16 kNotifText07It[];
extern const u16 kNotifText08It[];
extern const u16 kNotifText09It[];
extern const u16 kNotifText0AIt[];
extern const u16 kNotifText0BIt[];
extern const u16 kNotifText0CIt[];
extern const u16 kNotifText0DIt[];
extern const u16 kNotifText0EIt[];
extern const u16 kNotifText0FIt[];
extern const u16 kNotifText10It[];
extern const u16 kNotifText11It[];
extern const u16 kNotifText12It[];
extern const u16 kNotifText13It[];
extern const u16 kNotifText14It[];
extern const u16 kNotifText15It[];
extern const u16 kNotifText16It[];
extern const u16 kNotifText17It[];
extern const u16 kNotifText18It[];
extern const u16 kNotifText19It[];
extern const u16 kNotifText1AIt[];
extern const u16 kNotifText1BIt[];
extern const u16 kNotifText1CIt[];
extern const u16 kNotifText1DIt[];
extern const u16 kNotifText1EIt[];
extern const u16 kNotifText1FIt[];
extern const u16 kNotifText20It[];
extern const u16 kNotifText21It[];
extern const u16 kNotifText22It[];
extern const u16 kNotifText23It[];
extern const u16 kNotifText24It[];
extern const u16 kNotifText25It[];
extern const u16 kNotifText26It[];
extern const u16 kNotifText27It[];
extern const u16 kNotifText28It[];
extern const u16 kNotifText29It[];
extern const u16 kNotifText2AIt[];
extern const u16 kNotifText2BIt[];
extern const u16 kNotifText2CIt[];
extern const u16 kNotifText2DIt[];
extern const u16 kNotifText2EIt[];
extern const u16 kNotifText2FIt[];
extern const u16 kNotifText30It[];
extern const u16 kNotifText31It[];
extern const u16 kNotifText32It[];
extern const u16 kNotifText33It[];
extern const u16 kNotifText34It[];
extern const u16 kNotifText35It[];
extern const u16 kNotifText36It[];
extern const u16 kNotifText37It[];
extern const u16 kNotifText38It[];
extern const u16 kNotifText39It[];
extern const u16 kNotifText3AIt[];
extern const u16 kNotifText3BIt[];
extern const u16 kNotifText3CIt[];
extern const u16 kNotifText3DIt[];
extern const u16 kNotifText3EIt[];
extern const u16 kNotifText3FIt[];
extern const u16 kNotifText40It[];
extern const u16 kNotifText41It[];
extern const u16 kNotifText42It[];
extern const u16 kNotifText43It[];
extern const u16 kNotifText44It[];
extern const u16 kNotifText45It[];
extern const u16 kNotifText46It[];
extern const u16 kNotifText47It[];
extern const u16 kNotifText48It[];
extern const u16 kNotifText49It[];
extern const u16 kNotifText4AIt[];
extern const u16 kNotifText4BIt[];
extern const u16 kNotifText4CIt[];
extern const u16 kNotifText4DIt[];
extern const u16 kNotifText4EIt[];
extern const u16 kNotifText4FIt[];
extern const u16 kNotifText50It[];
extern const u16 kNotifText51It[];
extern const u16 kNotifText52It[];
extern const u16 kNotifText53It[];
extern const u16 kNotifText54It[];
extern const u16 kNotifText55It[];
extern const u16 kNotifText56It[];
extern const u16 kNotifText57It[];
extern const u16 kNotifText58It[];
extern const u16 kNotifText59It[];
extern const u16 kNotifText5AIt[];
extern const u16 kNotifText5BIt[];
extern const u16 kNotifText5CIt[];
extern const u16 kNotifText5DIt[];
extern const u16 kNotifText5EIt[];
extern const u16 kNotifText5FIt[];
extern const u16 kNotifText60It[];
extern const u16 kNotifText61It[];
extern const u16 kNotifText62It[];
extern const u16 kNotifText63It[];
extern const u16 kNotifText64It[];
extern const u16 kNotifText65It[];
extern const u16 kNotifText66It[];
extern const u16 kNotifText67It[];
extern const u16 kNotifText68It[];
extern const u16 kNotifText69It[];
extern const u16 kNotifText6AIt[];
extern const u16 kNotifText6BIt[];
extern const u16 kNotifText6CIt[];
extern const u16 kNotifText6DIt[];
extern const u16 kNotifText6EIt[];
extern const u16 kNotifText6FIt[];
extern const u16 kNotifText70It[];
extern const u16 kNotifText71It[];
extern const u16 kNotifText72It[];
extern const u16 kNotifText73It[];
extern const u16 kNotifText74It[];
extern const u16 kNotifText75It[];
extern const u16 kNotifText76It[];
extern const u16 kNotifText77It[];
extern const u16 kNotifText78It[];
extern const u16 kNotifText79It[];
extern const u16 kNotifText7AIt[];
extern const u16 kNotifText7BIt[];
extern const u16 kNotifText7CIt[];
extern const u16 kNotifText7DIt[];
extern const u16 kNotifText7EIt[];
extern const u16 kNotifText7FIt[];
extern const u16 kNotifText80It[];
extern const u16 kNotifText81It[];
extern const u16 kNotifText82It[];
extern const u16 kNotifText83It[];
extern const u16 kNotifText84It[];
extern const u16 kNotifText85It[];
extern const u16 kNotifText86It[];
extern const u16 kNotifText87It[];
extern const u16 kNotifText88It[];
extern const u16 kNotifText89It[];
extern const u16 kNotifText8AIt[];
extern const u16 kNotifText8BIt[];
extern const u16 kNotifText8CIt[];
extern const u16 kNotifText8DIt[];
extern const u16 kNotifText8EIt[];
extern const u16 kNotifText8FIt[];
extern const u16 kNotifText90It[];
extern const u16 kNotifText91It[];
extern const u16 kNotifText92It[];
extern const u16 kNotifText93It[];
extern const u16 kNotifText94It[];
extern const u16 kNotifText95It[];
extern const u16 kNotifText96It[];
extern const u16 kNotifText97It[];
extern const u16 kNotifText98It[];
extern const u16 kNotifText99It[];
extern const u16 kNotifText9AIt[];
extern const u16 kNotifText9BIt[];
extern const u16 kNotifText9CIt[];
extern const u16 kNotifText9DIt[];
extern const u16 kNotifText9EIt[];
extern const u16 kNotifText9FIt[];
extern const u16 kNotifTextA0It[];
extern const u16 kNotifTextA1It[];
extern const u16 kNotifTextA2It[];
extern const u16 kNotifTextA3It[];
extern const u16 kNotifTextA4It[];
extern const u16 kNotifTextA5It[];
extern const u16 kNotifTextA6It[];
extern const u16 kNotifTextA7It[];
extern const u16 kNotifTextA8It[];
extern const u16 kNotifTextA9It[];
extern const u16 kNotifTextAAIt[];
extern const u16 kNotifTextABIt[];
extern const u16 kNotifTextACIt[];
extern const u16 kNotifTextADIt[];
extern const u16 kNotifTextAEIt[];
extern const u16 kNotifTextAFIt[];
extern const u16 kNotifTextB0It[];
extern const u16 kNotifTextB1It[];
extern const u16 kNotifTextB2It[];
extern const u16 kNotifTextB3It[];
extern const u16 kNotifTextB4It[];
extern const u16 kNotifTextB5It[];
extern const u16 kNotifTextB6It[];
extern const u16 kNotifTextB7It[];
extern const u16 kNotifTextB8It[];
extern const u16 kNotifTextB9It[];
extern const u16 kNotifTextBAIt[];
extern const u16 kNotifTextBBIt[];
extern const u16 kNotifTextBCIt[];
extern const u16 kNotifTextBDIt[];
extern const u16 kNotifTextBEIt[];
extern const u16 kNotifTextBFIt[];
extern const u16 kNotifTextC0It[];
extern const u16 kNotifTextC1It[];
extern const u16 kNotifTextC2It[];
extern const u16 kNotifTextC3It[];
extern const u16 kNotifTextC4It[];
extern const u16 kNotifTextC5It[];
extern const u16 kNotifTextC6It[];
extern const u16 kNotifTextC7It[];
extern const u16 kNotifTextC8It[];
extern const u16 kNotifTextC9It[];
extern const u16 kNotifTextCAIt[];
extern const u16 kNotifTextCBIt[];
extern const u16 kNotifTextCCIt[];
extern const u16 kNotifTextCDIt[];
extern const u16 kNotifTextCEIt[];
extern const u16 kNotifTextCFIt[];
extern const u16 kNotifTextD0It[];
extern const u16 kNotifTextD1It[];
extern const u16 kNotifTextD2It[];
extern const u16 kNotifTextD3It[];
extern const u16 kNotifTextD4It[];
extern const u16 kNotifTextD5It[];
extern const u16 kNotifTextD6It[];
extern const u16 kNotifTextD7It[];
extern const u16 kNotifTextD8It[];
extern const u16 kNotifTextD9It[];
extern const u16 kNotifTextDAIt[];
extern const u16 kNotifTextDBIt[];
extern const u16 kNotifTextDCIt[];
extern const u16 kNotifTextDDIt[];
extern const u16 kNotifTextDEIt[];
extern const u16 kNotifTextDFIt[];
extern const u16 kNotifTextE0It[];
extern const u16 kNotifTextE1It[];
extern const u16 kNotifTextE2It[];
extern const u16 kNotifTextE3It[];
extern const u16 kNotifTextE4It[];
extern const u16 kNotifTextE5It[];
extern const u16 kNotifTextE6It[];
extern const u16 kNotifTextE7It[];
extern const u16 kNotifTextE8It[];
extern const u16 kNotifTextE9It[];
extern const u16 kNotifTextEAIt[];
extern const u16 kNotifTextEBIt[];
extern const u16 kNotifTextECIt[];
extern const u16 kNotifTextEDIt[];
extern const u16 kNotifTextEEIt[];
extern const u16 kNotifTextEFIt[];
extern const u16 kNotifTextF0It[];
extern const u16 kNotifTextF1It[];
extern const u16 kNotifTextF2It[];
extern const u16 kNotifTextF3It[];
extern const u16 kNotifTextF4It[];
extern const u16 kNotifTextF5It[];
extern const u16 kNotifTextF6It[];
extern const u16 kNotifTextF7It[];
extern const u16 kNotifTextF8It[];
extern const u16 kNotifTextF9It[];
extern const u16 kNotifTextFAIt[];
extern const u16 kNotifTextFBIt[];
extern const u16 kNotifTextFCIt[];
extern const u16 kNotifTextFDIt[];
extern const u16 kNotifTextFEIt[];
extern const u16 kNotifTextFFIt[];

const u16 *kNotifStringsIt[] = {
    kNotifText00It,
    kNotifText01It,
    kNotifText02It,
    kNotifText03It,
    kNotifText04It,
    kNotifText05It,
    kNotifText06It,
    kNotifText07It,
    kNotifText08It,
    kNotifText09It,
    kNotifText0AIt,
    kNotifText0BIt,
    kNotifText0CIt,
    kNotifText0DIt,
    kNotifText0EIt,
    kNotifText0FIt,
    kNotifText10It,
    kNotifText11It,
    kNotifText12It,
    kNotifText13It,
    kNotifText14It,
    kNotifText15It,
    kNotifText16It,
    kNotifText17It,
    kNotifText18It,
    kNotifText19It,
    kNotifText1AIt,
    kNotifText1BIt,
    kNotifText1CIt,
    kNotifText1DIt,
    kNotifText1EIt,
    kNotifText1FIt,
    kNotifText20It,
    kNotifText21It,
    kNotifText22It,
    kNotifText23It,
    kNotifText24It,
    kNotifText25It,
    kNotifText26It,
    kNotifText27It,
    kNotifText28It,
    kNotifText29It,
    kNotifText2AIt,
    kNotifText2BIt,
    kNotifText2CIt,
    kNotifText2DIt,
    kNotifText2EIt,
    kNotifText2FIt,
    kNotifText30It,
    kNotifText31It,
    kNotifText32It,
    kNotifText33It,
    kNotifText34It,
    kNotifText35It,
    kNotifText36It,
    kNotifText37It,
    kNotifText38It,
    kNotifText39It,
    kNotifText3AIt,
    kNotifText3BIt,
    kNotifText3CIt,
    kNotifText3DIt,
    kNotifText3EIt,
    kNotifText3FIt,
    kNotifText40It,
    kNotifText41It,
    kNotifText42It,
    kNotifText43It,
    kNotifText44It,
    kNotifText45It,
    kNotifText46It,
    kNotifText47It,
    kNotifText48It,
    kNotifText49It,
    kNotifText4AIt,
    kNotifText4BIt,
    kNotifText4CIt,
    kNotifText4DIt,
    kNotifText4EIt,
    kNotifText4FIt,
    kNotifText50It,
    kNotifText51It,
    kNotifText52It,
    kNotifText53It,
    kNotifText54It,
    kNotifText55It,
    kNotifText56It,
    kNotifText57It,
    kNotifText58It,
    kNotifText59It,
    kNotifText5AIt,
    kNotifText5BIt,
    kNotifText5CIt,
    kNotifText5DIt,
    kNotifText5EIt,
    kNotifText5FIt,
    kNotifText60It,
    kNotifText61It,
    kNotifText62It,
    kNotifText63It,
    kNotifText64It,
    kNotifText65It,
    kNotifText66It,
    kNotifText67It,
    kNotifText68It,
    kNotifText69It,
    kNotifText6AIt,
    kNotifText6BIt,
    kNotifText6CIt,
    kNotifText6DIt,
    kNotifText6EIt,
    kNotifText6FIt,
    kNotifText70It,
    kNotifText71It,
    kNotifText72It,
    kNotifText73It,
    kNotifText74It,
    kNotifText75It,
    kNotifText76It,
    kNotifText77It,
    kNotifText78It,
    kNotifText79It,
    kNotifText7AIt,
    kNotifText7BIt,
    kNotifText7CIt,
    kNotifText7DIt,
    kNotifText7EIt,
    kNotifText7FIt,
    kNotifText80It,
    kNotifText81It,
    kNotifText82It,
    kNotifText83It,
    kNotifText84It,
    kNotifText85It,
    kNotifText86It,
    kNotifText87It,
    kNotifText88It,
    kNotifText89It,
    kNotifText8AIt,
    kNotifText8BIt,
    kNotifText8CIt,
    kNotifText8DIt,
    kNotifText8EIt,
    kNotifText8FIt,
    kNotifText90It,
    kNotifText91It,
    kNotifText92It,
    kNotifText93It,
    kNotifText94It,
    kNotifText95It,
    kNotifText96It,
    kNotifText97It,
    kNotifText98It,
    kNotifText99It,
    kNotifText9AIt,
    kNotifText9BIt,
    kNotifText9CIt,
    kNotifText9DIt,
    kNotifText9EIt,
    kNotifText9FIt,
    kNotifTextA0It,
    kNotifTextA1It,
    kNotifTextA2It,
    kNotifTextA3It,
    kNotifTextA4It,
    kNotifTextA5It,
    kNotifTextA6It,
    kNotifTextA7It,
    kNotifTextA8It,
    kNotifTextA9It,
    kNotifTextAAIt,
    kNotifTextABIt,
    kNotifTextACIt,
    kNotifTextADIt,
    kNotifTextAEIt,
    kNotifTextAFIt,
    kNotifTextB0It,
    kNotifTextB1It,
    kNotifTextB2It,
    kNotifTextB3It,
    kNotifTextB4It,
    kNotifTextB5It,
    kNotifTextB6It,
    kNotifTextB7It,
    kNotifTextB8It,
    kNotifTextB9It,
    kNotifTextBAIt,
    kNotifTextBBIt,
    kNotifTextBCIt,
    kNotifTextBDIt,
    kNotifTextBEIt,
    kNotifTextBFIt,
    kNotifTextC0It,
    kNotifTextC1It,
    kNotifTextC2It,
    kNotifTextC3It,
    kNotifTextC4It,
    kNotifTextC5It,
    kNotifTextC6It,
    kNotifTextC7It,
    kNotifTextC8It,
    kNotifTextC9It,
    kNotifTextCAIt,
    kNotifTextCBIt,
    kNotifTextCCIt,
    kNotifTextCDIt,
    kNotifTextCEIt,
    kNotifTextCFIt,
    kNotifTextD0It,
    kNotifTextD1It,
    kNotifTextD2It,
    kNotifTextD3It,
    kNotifTextD4It,
    kNotifTextD5It,
    kNotifTextD6It,
    kNotifTextD7It,
    kNotifTextD8It,
    kNotifTextD9It,
    kNotifTextDAIt,
    kNotifTextDBIt,
    kNotifTextDCIt,
    kNotifTextDDIt,
    kNotifTextDEIt,
    kNotifTextDFIt,
    kNotifTextE0It,
    kNotifTextE1It,
    kNotifTextE2It,
    kNotifTextE3It,
    kNotifTextE4It,
    kNotifTextE5It,
    kNotifTextE6It,
    kNotifTextE7It,
    kNotifTextE8It,
    kNotifTextE9It,
    kNotifTextEAIt,
    kNotifTextEBIt,
    kNotifTextECIt,
    kNotifTextEDIt,
    kNotifTextEEIt,
    kNotifTextEFIt,
    kNotifTextF0It,
    kNotifTextF1It,
    kNotifTextF2It,
    kNotifTextF3It,
    kNotifTextF4It,
    kNotifTextF5It,
    kNotifTextF6It,
    kNotifTextF7It,
    kNotifTextF8It,
    kNotifTextF9It,
    kNotifTextFAIt,
    kNotifTextFBIt,
    kNotifTextFCIt,
    kNotifTextFDIt,
    kNotifTextFEIt,
    kNotifTextFFIt,
};

const u16 *(*kNotifStringsByLang[LANG_COUNT])[] = {
    (void*)kNotifStringsJa,
    (void*)kNotifStringsEn,
    (void*)kNotifStringsDe,
    (void*)kNotifStringsFr,
    (void*)kNotifStringsEs,
    (void*)kNotifStringsIt,
};
