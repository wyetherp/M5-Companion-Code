# Build your first physical CRUMB

**From a computer in your browser to a computer in your hand.**

Welcome! [CRUMB](https://buildcrumb.com) is a free workshop for building and personalizing computers. A CRUMB is a computer you build, adapt, or personalize for a purpose of your choosing.

If you completed [Build your first CRUMB](https://buildcrumb.com/guides/how-to-build-crumb/), you've already made a companion in your browser. Now we're going to give a companion its own physical computer. You don't need to complete the browser build first, and we're using new firmware rather than transferring the HTML file to the M5.

Our first companion is **PIP**: a small, friendly character with an animated face, button reactions, colorful lights, and sounds. Let's get it running before we start making changes.

No previous coding experience, soldering, Wi-Fi connection on the M5, or paid AI subscription is required. You only need an internet connection on your host computer to download the tools and code.

## What you need

- **[M5Stack FIRE v2.7](https://docs.m5stack.com/en/core/Fire_v2.7)** — the hardware used in this build. Other M5 models may require different code or board settings.
- A **USB-C data cable** that fits your computer (some cables only supply power).
- A Mac or Windows computer with internet access for setup; Arduino IDE also supports Linux.
- A free copy of Arduino IDE and the starter sketch below.

> **Before uploading:** the new program replaces the program currently running on your M5. Keep a copy of any existing source code you want to restore. On a brand-new M5, this means replacing the factory demo.

## Step 1 — Set up Arduino IDE

This is the most involved part of the build, but you generally only have to do it once per computer and development environment. If you already have the board package and libraries installed, you can skip the relevant substeps.

### 1.1 Download and install Arduino IDE

1. Go to [arduino.cc/en/software](https://www.arduino.cc/en/software/).
2. Download **Arduino IDE 2** for your operating system.
   - **Mac:** select the Apple Silicon or Intel version as appropriate. Open the downloaded installer and move Arduino IDE into Applications.
   - **Windows:** download and run the installer.
3. Open Arduino IDE.

### 1.2 Tell Arduino which computer we're using

Arduino needs the board package for M5Stack before it can compile and upload code for the FIRE.

1. Open **Preferences** (Windows: **File → Preferences**; Mac: **Arduino IDE → Settings/Preferences**, or press **⌘ + ,**).
2. Find **Additional Boards Manager URLs**.
3. Paste this official M5Stack URL into the field. If you already have URLs there, add it as another entry rather than replacing them.

```text
https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json
```

4. Click **OK** to save.
5. Open **Boards Manager** from the left sidebar.
6. Search for **M5Stack** and install the M5Stack board package.
7. Wait for the installation to finish. It can take a while on a slower computer.

### 1.3 Install the libraries

A library is reusable code that lets us work with the M5's screen, buttons, speaker, and RGB lights without programming each piece of hardware from scratch.

Open **Library Manager** in the left sidebar and search for and install each of these:

| Library | Author | What it helps with |
| --- | --- | --- |
| **M5Unified** | M5Stack | Device setup, buttons, speaker |
| **M5GFX** | M5Stack | Screen drawing and animation |
| **Adafruit NeoPixel** | Adafruit | RGB LED strips |

Choose **Install all** if Arduino asks to install dependencies. M5GFX may already be installed as a dependency of M5Unified; that's fine.

Once all three are installed, our initial software setup is complete.

## Step 2 — Get the starter code

We'll start with a complete program that has already been run on the FIRE hardware used for the video. No need to write or generate code yet.

### [Open PIP — your first companion](PIP/PIP.ino)

1. Open the PIP link above.
2. On GitHub, click the **Copy raw file** button, or open **Raw** and copy the entire code. Alternatively, use the download-raw-file button to save the `.ino` file.
3. In Arduino IDE, choose **File → New Sketch**.
4. Replace all of the default example code with the PIP code.
5. Save the sketch as **PIP** in its own folder.

If you downloaded the file instead, place `PIP.ino` in a folder called `PIP` and open it using **File → Open**. Arduino sketches should have matching folder and main file names.

> Open just one program at a time. Don't put PIP and the other example `.ino` files into a single Arduino sketch folder; each is a separate program.

## Step 3 — Upload and bring it to life

### 3.1 Connect your M5

Plug the FIRE into your Mac or Windows computer with the USB data cable. It should power on.

If the device is not recognized, see the USB troubleshooting section below before proceeding.

### 3.2 Select the board and port

In Arduino IDE:

1. Open **Tools → Board → M5Stack** and select **M5Fire**.
2. Open **Tools → Port** and choose the port belonging to your M5.
   - On Mac, it may appear as a `/dev/cu.usbserial...` or `/dev/cu.wchusbserial...` device.
   - On Windows, it will usually appear as a numbered COM port.
   - If you're unsure which port to choose, unplug the M5, check the list, plug it back in, and select the port that appeared.

Use the board's default settings for this initial build.

### 3.3 Upload

1. Click the **Upload** button (right-facing arrow) in the upper-left corner of Arduino IDE.
2. Arduino will compile the code and transfer it to your M5. The first compilation can take several minutes.
3. Wait for the upload to finish. Don't unplug the device during the upload.
4. Your M5 should restart into PIP.

You should see PIP's face, green breathing lights, and hear a short startup melody.

| Button | What happens |
| --- | --- |
| **A** | Say hello — PIP responds with a happy expression and sound. |
| **B** | Surprise PIP — its face and lights change. |
| **C** | Put PIP to sleep or wake it up. |

Try all three buttons. If the battery is charged, you can unplug the USB cable and PIP will continue to run independently.

## Congratulations — you've built your first physical CRUMB!

You've given a physical computer its own instructions, personality, and behavior. It runs locally and doesn't require an internet connection or AI model to operate.

The next step is the fun part: deciding what you want your computer to become.

## Make it yours

Save a copy of the original working PIP sketch so you can always return to it. You can make a completely new companion or customize the one you already have. Copy the prompt below into ChatGPT, Claude, or another coding assistant. It will start by asking what you want to build, then help turn your ideas into a program. You do not need to paste any existing code.

### Design your own companion with AI

```text
Act as my CRUMB building partner. Help me design a computer
companion that is useful or fun for me. I'm a beginner using
Arduino IDE and an M5Stack FIRE v2.7.

Start by asking: "What would you like your M5 computer to do?"
Ask one question at a time and wait for my answer. Do not
generate code until we have agreed on what we are building.
If I'm unsure, offer a few ideas: a study timer, a character,
a game, a reminder, or a controller for another computer.

Help me decide:
- What purpose the companion should serve.
- What it should look like and how it should behave.
- What the three buttons should do.
- Whether it needs sounds, lights, sensors or connectivity.

Confirm my exact M5 model before writing hardware-specific
code. Explain any limitations and suggest a simple first
version. Start offline unless I ask for connectivity. If an
idea needs an extra sensor, another computer or a cloud AI
service, explain that before we build it.

When we agree on a design, give me a complete, copy-paste
Arduino .ino sketch, the required libraries and board
selection, and short instructions for uploading and testing.
For the FIRE v2.7, use M5Unified and M5GFX for its hardware.
Use Adafruit NeoPixel if we need its 10 RGB LEDs on GPIO 15.
Use M5.update() for buttons and M5.Speaker.tone() for sound.
Keep the display in 320 x 240 landscape (rotation 0, with
a width/height check for older library versions). Use unique
color names to avoid conflicts with M5GFX.

I can start from scratch; I don't need an existing sketch.
If I provide a working sketch, preserve its hardware setup
unless we explicitly agree to change it.

Keep the code simple. Don't invent library functions or
claim you've tested firmware unless you have. Never include
real passwords or API keys in code. Help me understand
and fix errors one at a time. Once it works, help me decide
what to improve next.
```

Copy the resulting sketch into Arduino, verify or upload it, and test the change. If it fails to compile, share the relevant error with the coding assistant and ask for a correction, or re-upload your original working code.

AI can help write programs, but generated code can contain mistakes. Make one change at a time so it's easier to identify what went wrong. Don't paste passwords, API keys, or private information into prompts. PIP itself is a programmed companion, not an AI model running on the device.

## Explore more companions

Once PIP is working, try one of the other standalone programs in this repository. Create a new Arduino sketch for each example and copy in its complete code; do not combine them into a single sketch.

| Build | Code | What it does |
| --- | --- | --- |
| **PIP** (start here) | [PIP.ino](PIP/PIP.ino) | Animated personality, button reactions, lights and sound. |
| **Focus companion** | [m5timer1.ino](m5timer1.ino) | Adjustable timer with a companion interface. |
| **Connected companions** | [m5pair.ino](m5pair.ino) | Two M5s exchange greetings and coordinate a shared focus timer over ESP-NOW. |

For the connected-companion example, you'll need two FIRE devices. Near the top of the sketch, set `#define IS_PIP 1` for one device and `#define IS_PIP 0` for the other. Upload separately to each device and wait for **LINKED**. Press A to send a greeting. B starts a 25-minute timer (or pauses/resumes it); C starts a 10-second demonstration when idle or resets an active session. This is a local, unencrypted demonstration, not an internet messaging service.

The additional examples are optional experiments; get the starter running before trying them. The focus-timer source does not document a completed physical test.

## Troubleshooting

| Problem | What to try |
| --- | --- |
| M5 powers on, but no port appears | Try a different USB data cable, another USB port, or connecting directly instead of through a hub. Check the official USB driver instructions below if needed. |
| M5Fire doesn't appear in the board list | Check the Boards Manager URL and confirm the M5Stack board package finished installing. |
| Error mentioning `M5Unified.h`, `M5GFX.h`, or `Adafruit_NeoPixel.h` | Check Library Manager and install the missing library and its dependencies. |
| Upload fails or times out | Confirm **M5Fire** and the correct port, close other programs or Serial Monitor using the port, reconnect the M5, and try again. Try a lower upload speed if the option is available. |
| Upload succeeds but the screen looks wrong | Confirm you are using the FIRE v2.7 and the unmodified PIP starter sketch. Restart the device and check your M5GFX version. |
| Device switches off when unplugged | Charge the battery and test again with USB power connected. |

### USB drivers (if the port is missing or uploads fail)

The FIRE may use a CP2104 or CH9102 USB-to-serial chip. Follow the driver instructions for your operating system and hardware in the official [M5Stack FIRE Arduino upload guide](https://docs.m5stack.com/en/arduino/m5fire/program). Reconnect the M5 and check the Port menu again after installing the appropriate driver.

### Still stuck?

Read the first relevant error in the Arduino output, rather than just the final “exit status 1” line. Include your board model, Arduino IDE version, M5Stack board package version, installed library versions, and the relevant error when asking for help.

## Official setup references

- [Arduino IDE download and installation](https://support.arduino.cc/hc/en-us/articles/360019833020-Download-and-install-Arduino-IDE)
- [M5Stack board package installation](https://docs.m5stack.com/en/arduino/arduino_board)
- [Arduino library installation](https://support.arduino.cc/hc/en-us/articles/5145457742236-Install-libraries-in-the-Arduino-IDE)
- [Selecting a board and port](https://support.arduino.cc/hc/en-us/articles/4406856349970-Select-board-and-port-in-Arduino-IDE)
- [M5Stack FIRE v2.7 hardware documentation](https://docs.m5stack.com/en/core/Fire_v2.7)
- [M5Stack FIRE compilation and upload](https://docs.m5stack.com/en/arduino/m5fire/program)

The original starter's behavior was demonstrated on FIRE hardware. A fresh-install walkthrough and the exact installed package/library versions have not yet been independently recorded and verified.

---

[Build your first CRUMB](https://buildcrumb.com/guides/how-to-build-crumb/) · [Explore the CRUMB Library](https://buildcrumb.com/build/) · [buildcrumb.com](https://buildcrumb.com)

**Make technology yours.**
