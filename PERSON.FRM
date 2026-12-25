; SpIDE form
form person "Person" dialog 608 348 modal
label p0 8 8 80 16 "First name:"
edit first 96 8 200 16 "" max=30
label p1 8 28 80 16 "Surname:"
edit last 96 28 200 16 "" max=30
label p2 8 48 80 16 "Company:"
edit company 96 48 200 16 "" max=40
label p3 8 68 80 16 "Title:"
edit title 96 68 200 16 "" max=30
label p4 8 88 80 16 "Groups:"
edit groups 96 88 200 16 "" max=60
label p5 8 108 80 16 "Birthday:"
edit birthday 96 108 200 16 "" max=10
label p6 8 128 80 16 "Mobile:"
edit mobile 96 128 200 16 "" max=24
label p7 8 148 80 16 "Home tel.:"
edit phone 96 148 200 16 "" max=24
label p8 8 168 80 16 "Work tel.:"
edit workphone 96 168 200 16 "" max=24
label p9 8 188 80 16 "Fax:"
edit fax 96 188 200 16 "" max=24
label p10 8 208 80 16 "Mail:"
edit mail 96 208 200 16 "" max=60
label p11 8 228 80 16 "Work mail:"
edit workmail 96 228 200 16 "" max=60
label p12 8 248 80 16 "Web:"
edit web 96 248 200 16 "" max=60
label q0 312 8 208 16 "At home"
label q1 312 28 72 16 "Street:"
edit street 392 28 200 16 "" max=70
label q2 312 48 72 16 "Town:"
edit town 392 48 200 16 "" max=30
label q3 312 68 72 16 "Region:"
edit region 392 68 200 16 "" max=30
label q4 312 88 72 16 "Postcode:"
edit postcode 392 88 200 16 "" max=12
label q5 312 108 72 16 "Country:"
edit country 392 108 200 16 "" max=30
label q6 312 128 208 16 "At work"
label q7 312 148 72 16 "Street:"
edit wstreet 392 148 200 16 "" max=70
label q8 312 168 72 16 "Town:"
edit wtown 392 168 200 16 "" max=30
label q9 312 188 72 16 "Region:"
edit wregion 392 188 200 16 "" max=30
label q10 312 208 72 16 "Postcode:"
edit wpostcode 392 208 200 16 "" max=12
label q11 312 228 72 16 "Country:"
edit wcountry 392 228 200 16 "" max=30
label p13 8 272 80 16 "Notes:"
edit note 96 272 496 16 "" max=120
edit note2 96 292 496 16 "" max=120
button ok 192 320 96 16 "OK" default click=on_person_ok
button cancel 320 320 96 16 "Cancel" cancel
