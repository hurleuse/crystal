# Protection

`iw6mp64_ship.exe` is wrapped by Arxan: both `.text` sections hold ciphertext on disk and plain code in the running
process, and the wrapper decrypts the difference in place while it starts. There is no checksum to defeat.

- **The file and the image differ, and the image is what the dumps show.** At `0x1404B9139` the file holds
  `26 8F A7 A8 C6 2E FE 76 …` and the running image holds `8A 2B 3C 08 5D CD 26 …`. Anything read from
  `re_reference/` is the decrypted form.
- **The decryption runs as obfuscated code, at startup.** Stolen blocks in `.text` and the second `.text`
  (`0x149958000`-`0x14AD3E000`) pass control through stack-swapped jumps (`jmp qword ptr [rsp-8]`), and the blocks
  that write code share one shape: `mov [rdx+rcx*4], eax; add dword ptr [rbp+X], -1`. `rdx` points into `.text`, the
  plaintext dword is on the stack, and the ciphertext comes from a table inside the protected segment. This build runs
  310 of them, about 17 of which carry a non-zero index and rewrite five dwords each.
- **Do not "repair" those loops.** A hook that treats the table as an expected checksum and writes its value back
  replaces the plaintext dword with ciphertext, so the game later jumps into an undecrypted gap and dies; with the
  probe that used to live here the fault was `0x14A6737B6`, four bytes past the end of `sub_14A673774`, and the
  "`fixed=87`" in its log was 17 unpack loops times five dwords, not 87 failed checks.
- **No integrity check was found.** With no protection-specific code at all the game reaches the menu and plays a
  private match. A patch that crashes "inside the protected section" is consistent with the unpacker writing over
  `.text` at startup, so a patch has to land after the loop that covers it; it is not evidence of a comparison that a
  hook has to satisfy.
