# Interface checks

Open the [live simulator](https://enigma-machine-ten.vercel.app/) for the browser checks. Use sample text for these checks. Use a separate browser profile and an empty working directory for the native application.

## Check the history

1. Start the simulator with the default settings.
2. Enter `AAAAA`.
3. Make sure that the output is `BDZGO`.
4. Reset the rotors.
5. Make sure that the rotor positions are `AAA`.
6. Make sure that both logs still contain five letters.
7. Enter `BDZGO`.
8. Make sure that the last five output letters are `AAAAA`.
9. Close the simulator.
10. Open the same simulator again.
11. Make sure that each log contains ten letters.
12. Select the clear control.
13. Cancel the operation.
14. Make sure that both logs still contain ten letters.
15. Select the clear control again.
16. Confirm the operation.
17. Open the simulator again.
18. Make sure that both logs are empty.

## Check the controls

| Interface | Action | Expected result |
| --- | --- | --- |
| Browser | Select each of the 26 keys once. | The input log contains each letter once. |
| Browser | Download each log. | Each file contains 26 records with time stamps. |
| Browser | Select the same rotor twice in **Settings**. Select **Apply**. | The simulator rejects the selection. |
| Desktop | Right-click A. Right-click V. | The plugboard shows the pair AV. |
| Desktop | Select the pair AV. | The simulator removes the pair. |
| Desktop | Enter letters in **Rotor search**. Select **Cancel**. | The logs and rotor positions stay the same. |
| Terminal | Enter 60 letters. Press Page Up. | The display shows the first 50 letters. |
| Terminal | Press End. | The display shows the last 50 letters. |
