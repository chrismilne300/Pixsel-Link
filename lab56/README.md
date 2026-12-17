# Lab56 — secondary core reset ordering

Lab53 run 50027402986: both stock and ROM-entry compiled and trace collection passed, but both observed A=0 B=1 C=0 D=40082dbc, phase 0, no acknowledgement. Not a firmware boot pass. Lab56 compares stock against setting entry and enabling clock before reset pulse, instead of reset before entry and clock. Controlled emulator-only hypothesis, no bypass or production change. Workflow 69a7c2473d9d44a8f9e4dfea7412143dfd340f33 pending. Lab54 and Lab55 compiling at start. Physical electrical ownership and timing remain unverified.
