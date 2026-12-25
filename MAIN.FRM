; SpIDE form
form main "FContact" window 560 272 sizable remember close=on_main_close key=on_main_key drop=on_drop resize=on_main_resize
toolbar bar 0 0 200 24 "=NEWPERSON.IMG ~New\n=EDIT.IMG ~Change\n=DELETE.IMG ~Delete\n-\n=LETTER.IMG ~Copy the address\n=TABLE.IMG ~Send to FSheet" click=on_bar across=stretch
label l1 208 5 40 16 "Find:" across=right
edit look 248 5 144 16 "" max=30 change=on_look across=right
combo group 400 4 152 16 "Everyone" change=on_group across=right
table list 0 26 288 244 "Name:22\nTelephone:15" change=on_list click=on_list_open across=share down=stretch
canvas card 288 26 272 244 "" draw=on_card_draw click=on_card_click across=share down=stretch
