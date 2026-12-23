# Optional Forgotten Projector reminder

This example requires the control build, Home Assistant and a phone with Companion App actionable notifications. It assumes a streamer on HDMI 3 that explicitly reports `off`. A paused or idle player does not qualify.

1. Copy [templates.yaml](templates.yaml) and [automation.yaml](automation.yaml) into your own configuration workspace. In both copies replace `media_player.your_streamer` and check every BenQ entity ID against Developer Tools → States. Replace every `notify.mobile_app_your_phone` with the correct notification action. If using another input, change every occurrence of HDMI 3 in both files.
2. Merge the list from templates.yaml under the existing top-level `template:` key in Home Assistant. Validate your configuration, then reload template entities. Check that the generated timer, alert and recent-alert IDs match the references.
3. Create an automation in the YAML editor using automation.yaml. Use the ID `automation.forgotten_projector` for the recent-alert indicator. Review the shutdown button target before enabling.
4. For a first test, replace the button.press step with a logbook entry in a test instance. Check cancellation by waking the streamer. Restore the button only when satisfied.

After 15 continuous minutes with power and link on, HDMI 3 selected and the streamer off, the automation asks once. A five-minute window accepts a matching action for that episode. Keep on, dismissal or timeout leaves the projector running. Shutdown checks the live conditions and controller status, sends one press and waits up to three minutes for standby. An unconfirmed result produces a warning without a retry.

The original automation was tested with simulated actions. Phone delivery and a complete shutdown through cooling depend on your setup. This example does not need dashboard changes or administrative deployment scripts.
