#pragma once

// The shop: A + B opens it (once the first money is in), BTN_TURN (A) closes it, BTN_DO (B) buys.
// The whole screen; the mine keeps working behind it.
bool shopOpen();
void openShop();
void updateShop(); // reads buttons while shopOpen()
void drawShop();
