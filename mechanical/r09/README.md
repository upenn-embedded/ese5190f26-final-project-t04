# ThermoPal R09 enclosure

R09 replaces the removable trays with fixed boards on standard insulating standoffs and drilled brackets. The A board moves 4 mm rearward for front-shell clearance. The original removable rear cover, single DC inlet, screen assembly and thermal cup stack are retained.

## Print list

[Parts, quantities, and dimensions](print-list.csv) · [Printable STL package](ThermoPal-R09-print-files.zip) · [Assembly views](assembly-views.png) · [CAD verification](verification.json) · [Mounting coordinates](mounting-layout.csv) · [CAD source](ThermoPal-R09-cad-source.zip)

The complete assembly uses **22 prints** when standard feet, underside joining straps, cable restraints and board supports are used. The 22 include sixteen black functional prints and six character pieces. Print four matching clips from #45, #54 or #55 after measuring the actual fan flange. The archive contains all three alternatives. The eye pupils, glints, belly, mouth and foot accents can be painted. The existing character colors are yellow, green, cream and brown where appropriate.

Use individual STL files, millimeters and 100% scale. The print orientation is the orientation stored in the STL. Compare support and contact surfaces in the workshop slicer for large shells. Keep supports away from the screen face and disk seating surfaces. Use stock feet that provide approximately 14 mm of bottom intake clearance. Fit two stock joining straps to the existing bottom mounting holes. The feet and straps are hardware, not included as STL files.

## Black buttons

Left MODE has a flat round face, center SET has a raised dot, and right START/CANCEL has a shallow dished face. Each guide nose is 8.1 mm in diameter and fits the existing 9.6 mm bore. The 11.4 mm internal flange retains the cap. The STL places the tactile face upward so slicer support can sit under the internal flange. Insert the three caps from inside before fitting the switch strip and #20 bracket. Check with the actual switches that each key returns freely and does not close the switch at rest. The nominal modeled gap to the switch face is 0.45 mm. Electrical actuation travel depends on the physical switch.

## Fixed electronics and cup platform

Use four insulating standoffs at the A board holes in the revised #04. The mounting table locates the base bores relative to the lower-left minimum of the flat #04 STL. Mount the ATmega and B board to upper stock brackets with insulated supports, securing the USB coupling and strain relief separately. The CAD includes support envelopes and reference board positions. Mark the bracket holes from the actual electronics and confirm access for screws and USB before drilling. Retain screw clearances and solder-joint isolation. Leave the cold-side expansion zone unoccupied for an optional voice module.

Fit the A board first, then the MCU supports and the power supports. Place plug connections and test points toward the removable rear cover. To take out the lower board, disconnect its harness and remove the upper support assemblies in reverse order.

The disk rests on the original TEC contact plate at the center; use three thin hard shims on the cup rim's existing ledges for stable peripheral support. Fit the trim with its anti-lift clearances after verifying contact at the center and stability at the edge.

The assembly and sweeps were checked digitally. The first build still needs actual switch travel, print fit, wire slack and thermal checks.
