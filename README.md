<div align="center">

# Enigma M3

**Three rotors · 26 lamps · One key for each letter**

**[Open Enigma M3 online](https://enigma-machine-ten.vercel.app/)**

[Use the simulator](#use-the-simulator) · [Build the C application](#build-the-c-application) · [Deploy to Vercel](#deploy-to-vercel) · [Run the tests](#run-the-tests)

[![Browser simulator with a three-rotor machine and the input and output logs](assets/browser.png)](https://enigma-machine-ten.vercel.app/)

</div>

Type a letter. The rotors move. A lamp shows the output letter. The message log keeps both letters.

> [!CAUTION]
> Use this simulator for education only. The input log contains the original text. Do not enter confidential information.

## Use the simulator

Open [enigma-machine-ten.vercel.app](https://enigma-machine-ten.vercel.app/). To use a local copy, run this command from the project directory.

```sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory web
```

Open [the local simulator](http://127.0.0.1:8000).

### Check the machine

1. Select **Settings**.
2. Select **Defaults**.
3. Select **Apply**.
4. Remove all plugboard pairs.
5. Enter `AAAAA`. The last five output letters must be `BDZGO`.
6. Select **Reset rotors**.
7. Enter `BDZGO`. The last five output letters must be `AAAAA`.

| Setting | Default value |
| --- | --- |
| Rotors, left to right | I · II · III |
| Rings | 01 · 01 · 01 |
| Start positions | A · A · A |
| Reflector | UKW-B |
| Plugboard | No pairs |

### Change the browser settings

| Task | Procedure |
| --- | --- |
| Change the rotor order | Select **Settings**. Select three different rotors. Select **Apply**. |
| Change a start position or ring | Select **Settings**. Change the value. Select **Apply**. |
| Move one rotor | Select an arrow next to the rotor. |
| Connect two letters | Select **Plugboard**. Select two unused keys. |
| Remove a connection | Select the pair below the keyboard. |
| Copy all letters from one log | Select **Copy** next to the log name. |
| Download a log with time stamps | Select **↓ .log** next to the log name. |

The display puts letters in groups of five. The spaces are for display only.

## Keep or clear the history

**Reset rotors** returns the rotors to their start positions. It keeps both logs.

**Clear** deletes both logs after confirmation. It keeps the current rotor positions.

| Interface | Storage | When you open the simulator again |
| --- | --- | --- |
| Browser | Local storage for this site and browser profile | The simulator restores the letters, settings and rotor positions. |
| Desktop and terminal | `input.log` and `output.log` in the working directory | The simulator reads each file separately. It starts with the default settings or the selected preset. |
| Command line and pipe | Standard output | The command has no effect on the logs. |

Use one session at a time. The browser does not send messages to a server. A different site address has separate storage.

Download both logs before you delete site data. Private browsing, storage limits and browser settings can prevent storage. A downloaded file stays on your device after you clear the display.

## Build the C application

Install a C99 compiler, Make, pkg-config and the ncurses development files. For the desktop interface, install [raylib](https://www.raylib.com/). The desktop build was tested with raylib 5.5.

```sh
git clone https://github.com/rehaan-ahmad/enigma-machine.git
cd enigma-machine
make
./enigma
```

If pkg-config cannot find raylib, the application opens the terminal interface. After you install raylib, run `make clean`. Then run `make` again.

![Desktop application with rotor windows, lamps, keys and two history panels](assets/preview.png)

| Task | Desktop · `./enigma --gui` | Terminal · `./enigma --tui` |
| --- | --- | --- |
| Enter letters | Type A–Z or select a key. | Type A–Z. |
| Reset the rotors | Press Backspace. | Press Backspace or `\|`. |
| Read earlier or later entries | Use the mouse wheel or Page Up and Page Down. | Press Page Up or Page Down. |
| Show the last entry | Select **Latest**. | Press End. |
| Delete both logs | Select **Clear...**. Select **Clear both**. | Press F2. Press Y. |
| Exit | Press Esc. | Press Esc. |

Use a terminal with at least 70 columns and 21 rows.

On the desktop, click a rotor to move it forward. Right-click it to move it back. Right-click two keys to connect them. Select a pair to remove it.

<details>
<summary><strong>Desktop rotor search</strong></summary>

The search uses the complete output log. Use a single message with rings 01, 01, 01 and no plugboard pairs.

1. Select **Rotor search**.
2. Enter 3 to 30 letters that you expect in the original message.
3. Select **Search**.

The window can stop responding during the search. The first match replaces the machine settings. A short sequence can give an incorrect match.

</details>

### Use the command line

Use uppercase letters. The command copies other characters without moving the rotors.

```sh
./enigma --encrypt AAAAA
printf 'BDZGO\n' | ./enigma
./enigma --help
```

<details>
<summary><strong>Load a JSON preset</strong></summary>

Save this example as `presets/demo.enigma`. Create the directory if necessary. Ring numbers start at 1. Position numbers start at 0 for A.

```json
{
  "rotors": ["I", "II", "III"],
  "ring_settings": [1, 1, 1],
  "start_positions": [0, 0, 0],
  "reflector": "UKW-B",
  "plugboard": [["A", "V"], ["B", "S"]]
}
```

```sh
./enigma --preset demo --encrypt HELLO
```

</details>

## Deploy to Vercel

The [live simulator](https://enigma-machine-ten.vercel.app/) runs on Vercel. To deploy your own copy, follow these steps.

1. Push the project files to your Git repository.
2. Import the repository into Vercel.
3. Keep the repository root as the project directory.
4. Use the **Other** framework preset.
5. Leave the build command empty.
6. Select **Deploy**.
7. Open the deployment URL.
8. Do the [machine check](#check-the-machine).
9. Reload the page. Make sure that both logs still show the letters.

[vercel.json](vercel.json) selects `web/` as the [output directory](https://vercel.com/docs/project-configuration/vercel-json#outputdirectory). The site needs no server functions, database or environment variables. Keep local logs outside `web/`.

## Run the tests

```sh
make test
node tests/browser.mjs
```

The C tests check the cipher, double stepping, log storage, scrolling and deletion. The Node.js test compares the browser cipher with the C application. The tests use temporary files.

See the [interface checks](GUI_TRANSITION.md) for manual tests.

---

The C application uses [ncurses](https://invisible-island.net/ncurses/), [raylib](https://www.raylib.com/) and [cJSON](https://github.com/DaveGamble/cJSON). The desktop font is [Liberation Mono](assets/LICENSE).
