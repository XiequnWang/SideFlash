#pragma once

// Keep a user-placed window on its original screen when possible. Recentre
// on the invoking display if the old position belongs to another display.
// Preserve the title bar even on a desktop smaller than the settings page.
static inline NSRect settingsFrame(NSRect frame,NSRect visible,BOOL first){
    if(NSIsEmptyRect(visible))return frame;
    if(first||!NSPointInRect(NSMakePoint(NSMidX(frame),NSMidY(frame)),visible)){
        frame.origin.x=round(NSMidX(visible)-NSWidth(frame)/2);
        frame.origin.y=round(NSMidY(visible)-NSHeight(frame)/2);
    }
    frame.origin.x=MAX(NSMinX(visible),MIN(NSMinX(frame),NSMaxX(visible)-NSWidth(frame)));
    frame.origin.y=MIN(NSMaxY(visible)-NSHeight(frame),MAX(NSMinY(frame),NSMinY(visible)));
    return frame;
}
