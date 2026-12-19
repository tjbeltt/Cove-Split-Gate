# Split Gate by Cove
 A dual-band downward expansion plugin designed to help with the gating of specific frequency bands. 
 The bands are separated by Linkwitz Riley filters, which are typically used for crossovers. Due to 
 this, there is a small phase shift at the crossover point, but the upside is that it is quick enough 
 to use in real time. If you want to use this on a multi-mic'd source (AKA a snare drum in a drumset), 
 be aware of that phase shift.

 There is Gain Reduction meters surrounding the large threshold knob in the center. Each band has their own gain reduction knobs.

 ## There are 6 basic parameters for each gate:

 ### Threshold
 What level the gate should start decreasing volume at. Hold Shift and Drag to separate the thresholds for each band. Shift and Double Click to relink the band's thresholds.

 ### Ratio
 How much the gate should decrease the level in the high band (higher ratio = more volume loss)

 ### Cleanup
 A soft ratio increase to tame the low-band exclusively.

 ### Attack
 How quickly the gate should open up after being closed

 ### Release
 How quickly the gate should close after volume drops below the threshold


 All of these parameters have been given generously low amounts, which can cause distortion. Be aware when setting attack/release/hold too low.

 
