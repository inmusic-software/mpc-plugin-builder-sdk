how good are the new changes in your view?
 ┃ 
 ┃   Honestly, the v1.3.0 changes are a major playability upgrade over v1.2.x—less "spec-sheet features"   
 ┃   and much closer to how an instrument actually feels on an MPC. Here is a candid breakdown of what hits
 ┃   hardest and the couple of things worth checking on real hardware:                                     
 ┃                                                                                                         
 ┃   Where It Really Pays Off                                                                              
 ┃                                                                                                         
 ┃   1. Polyphonic (0xA0) + Channel (0xD0) Aftertouch Fix (9.5/10):                                        
 ┃       • Catching that mpc::MidiEvent::isAftertouch() only matched 0xD0 while MPC pads default to 0xA0   
 ┃       Poly Pressure solves why pad pressure felt dead out of the box.                                   
 ┃       • Routing pressure into Formant Q (+0.28 focus), Lip Drive (+0.45), Wobble Depth (+0.30), Toot    
 ┃       swell, and +2.5 dB presence—while cutting the vowel-morph push in half (+0.22 instead of +0.      
 ┃       40)—means leaning into a pad actually opens and snarls the tube instead of clamping it into a dark
 ┃       muffled U.                                                                                        
 ┃   2. Direct-Tap Divisions + 70 ms Q-Link Debounce (9.5/10):                                             
 ┃       • Previously, turning Wobble Rate from 1/8 to 1/16 recomputed ppqPos / stepBeats through 1/8D and 
 ┃       1/8T, firing false stepWrapped tongue-slap clicks on every intermediate tick.                     
 ┃       • Combining 9 direct-tap buttons on screen with a 70 ms debounce + suppressNextStepSlap_ on       
 ┃       encoder turns fixes the root cause in both UI and DSP, while dropping to 0 ms latency whenever the synth is idle.                                                                                    
 ┃   3. Patterns Screen Ergonomics & 4 Sub-Pages (9/10):                                                   
 ┃       • Swapping set-and-forget Pocket Offs out for Vowel Morph + Vowel Peak on Q1/Q2 (beside Wobble    
 ┃       Depth and Tongue Snap) turns F5 from a static preset picker into the best live jam page in the    
 ┃       plugin: tap patterns and divisions with one hand, work mouth cavity + snap on the bottom Q-Links  
 ┃       with the other.                                                                                   
 ┃       • Splitting 48 patterns into 4 × 12 themed banks (TRAD, CLUB, POLY, VOW) also made the tiles ~50% 
 ┃       wider (295×88), so the step/sniff barcodes are actually readable at arm's length.                 
 ┃   4. CC64 Footswitch Drone Latch (9/10):                                                                
 ┃       • Simple, zero-CPU addition, and on an Advance 49 + MPC setup it frees both hands to ride the 8   
 ┃       endless knobs while legato root changes still glide smoothly.                                     
 ┃                                                                                                         
 ┃                                                                                                         
 ┃   Two Things Worth Listening For on Hardware                                                            
 ┃                                                                                                         
 ┃   1. Heavy Pad Hits + High Lip Drive Presets (ROAR: / PSY:):                                            
 ┃       • At zero pressure, all 96 presets are untouched, and tootAt was scaled conservatively (0.55), buton presets that already sit at 75–85% Lip Drive and 85%+ Vowel Peak (e.g., PSY: Goa 303 Tube,     
 ┃       ROAR: DidjeZilla), mashing the pad to 127 will push SafetyLimiter harder because gainScale (+2.5  
 ┃       dB) + tootAt + focus stack together. Listen on your MPC pads to check whether max pressure feels  
 ┃       gloriously gnarly or slightly squashed on aggressive patches.                                     
 ┃   2. F5 4-Sub-Tab Cycling Muscle Memory:                                                                
 ┃       • Pressing F5 cycles 1/4 → 2/4 → 3/4 → 4/4 cleanly (same pattern proven in Mushin), though going  
 ┃       back from SubTab 2 to SubTab 1 takes three taps of F5. Grouping by genre (TRAD / CLUB / POLY /    
 ┃       VOW) minimizes cross-bank jumping during a track, which keeps that trade-off well worth having 48 
 ┃       direct-tap patterns with zero rotary scrolling.                  
