---
title: 7. Protection
description: A bridge rectifier and an 82 V clamp keep spikes on the phone wires away from the AG1171.
---

Add this before regular use. It protects the AG1171 from static and spikes on the phone wires (the datasheet's Figure 4: a diode bridge and an 82 V clamp). The datasheet calls it "the minimum overvoltage protection that should be used".

1. Push the **DF04M** across the middle channel at **columns 56 and 58**, like a chip: two legs in row e, two in row f. Its top is printed **~ ~ + −**: note which column each sign is in.
2. Jumper one **~** column → the **pin 2 (TIP) column**, and the other **~** column → the **pin 1 (RING) column**. Either way round works.
3. Jumper the **−** column → a **− rail**.
4. **P6KE82A:** its **striped end** in the **+** column, the plain end in a **− rail**. The stripe matters.

<div class="check">

**Check:** the hook, ring, dial and audio tests from the last two steps still work.

</div>
