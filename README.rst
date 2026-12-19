OBS Studio <https://obsproject.com>
===================================

Windows controller integration
------------------------------

On first load OBS starts chiaki-ng-controller in the ChiakiForge bundle.
For separate installations set the Windows user environment variable
``CHIAKI_CONTROLLER_EXE`` to the full path of the new ``chiaki.exe`` before
starting OBS. Without either, OBS runs on its own. Closing the last linked
OBS instance asks the connected PS5 to rest. A manually started Chiaki
session stays independent.

Windows updates
---------------

This fork skips the official OBS update check and What's New panel at startup,
even with automatic updates enabled in an existing profile. Official update
and repair actions are disabled. Use **Help > Release Notes** to open this
fork's `GitHub Releases <https://github.com/ruhui12621-hub/obs-studio/releases>`_
and choose a Windows build manually.

Built-in FSR 1 for Windows
--------------------------

New Video Capture Device sources have FSR 1 enabled by default. Clear the
checkbox when creating a source to keep its original size and layout.
With the option enabled, the new scene item fits inside the current canvas
without cropping. Its bounds are set at creation time. Existing sources
and scenes are left unchanged.

Under **Filters ¡ú Effect Filters**, choose **FSR 1 Upscaler (EASU + RCAS)**
to add it manually. The target height follows the base canvas by default,
with 1440p and 2160p overrides. RCAS defaults to 60. Set it to zero for
EASU alone. HDR and inputs already at or above the target height bypass
the shader. This does not change the recording or streaming resolution.

Based on `obs-fsr1-upscaler ef2a2a1 <https://github.com/ruhui12621-hub/obs-fsr1-upscaler/tree/ef2a2a1e40c632db5f8b5818e59e4d4b54c17da4>`_.
The built-in filter uses the original source ID and settings. Disable the
standalone obs-fsr1 plugin before running this build to avoid duplicate
registration.

Windows audio monitoring in this fork
-------------------------------------

After Windows assigns a new endpoint ID to a headset, OBS can show active
audio meters while monitoring stays silent. The log may report
``Failed to get device: 80070490``.

When a profile loads, this fork checks the saved endpoint and its stable ID
against active playback devices. If neither works, it uses the saved name
only when exactly one active device matches it. A failed first connection
also stays registered so changing the monitoring device can restore playback
without toggling monitoring on each source.

The default device selection and Windows volume settings are left alone.
If the device name changed or several outputs have the same name, select the
intended monitoring device in OBS. This change is specific to this fork.

.. image:: https://github.com/obsproject/obs-studio/actions/workflows/push.yaml/badge.svg?branch=master
   :alt: OBS Studio Build Status - GitHub Actions
   :target: https://github.com/obsproject/obs-studio/actions/workflows/push.yaml?query=branch%3Amaster

.. image:: https://badges.crowdin.net/obs-studio/localized.svg
   :alt: OBS Studio Translation Project Progress
   :target: https://crowdin.com/project/obs-studio

.. image:: https://img.shields.io/discord/348973006581923840.svg?label=&logo=discord&logoColor=ffffff&color=7389D8&labelColor=6A7EC2
   :alt: OBS Studio Discord Server
   :target: https://obsproject.com/discord

What is OBS Studio?
-------------------

OBS Studio is software designed for capturing, compositing, encoding,
recording, and streaming video content, efficiently.

It's distributed under the GNU General Public License v2 (or any later
version) - see the accompanying COPYING file for more details.

Quick Links
-----------

- Website: https://obsproject.com

- Help/Documentation/Guides: https://github.com/obsproject/obs-studio/wiki

- Forums: https://obsproject.com/forum/

- Build Instructions: https://github.com/obsproject/obs-studio/wiki/Install-Instructions

- Developer/API Documentation: https://obsproject.com/docs

- Donating/backing/sponsoring: https://obsproject.com/contribute

- Bug Tracker: https://github.com/obsproject/obs-studio/issues

Contributing
------------

- If you would like to help fund or sponsor the project, you can do so
  via `Patreon <https://www.patreon.com/obsproject>`_, `OpenCollective
  <https://opencollective.com/obsproject>`_, or `PayPal
  <https://www.paypal.me/obsproject>`_.  See our `contribute page
  <https://obsproject.com/contribute>`_ for more information.

- If you wish to contribute code to the project, please make sure to
  read the coding and commit guidelines:
  https://github.com/obsproject/obs-studio/blob/master/CONTRIBUTING.md
  
- Code for the project follows the code style guidelines, located
  here: https://github.com/obsproject/obs-studio/blob/master/CODESTYLE.md

- Developer/API documentation can be found here:
  https://obsproject.com/docs

- If you wish to contribute translations, do not submit pull requests.
  Instead, please use Crowdin.  For more information read this page:
  https://obsproject.com/wiki/How-To-Contribute-Translations-For-OBS

- Contributors to OBS Studio and related repositories are expected to
  follow our Code of Conduct, which can be read here:
  https://github.com/obsproject/obs-studio/blob/master/COC.rst

- Other ways to contribute are by helping people out with support on
  our forums or in our community chat.  Please limit support to topics
  you fully understand -- bad advice is worse than no advice.  When it
  comes to something that you don't fully know or understand, please
  defer to the official help or official channels.


SAST Tools
----------

`PVS-Studio <https://pvs-studio.com/pvs-studio/?utm_source=website&utm_medium=github&utm_campaign=open_source>`_ - static analyzer for C, C++, C#, and Java code.
