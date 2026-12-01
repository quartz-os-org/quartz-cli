# quartz CLI

This repository owns the quartz system command and interactive Scheme
shell. [TinyScheme](https://github.com/quartz-os-org/tinyscheme) is the
selected interpreter for the native shell.
Both clients use the same interfaces and authorization path for system
configuration and deployment. The reference build runs its existing
Guile entry point from `quartz-system` on the build host.

Build the pinned interpreter with `make fetch`, then run `make check`.
`make install` installs the shell as `quartz`. Start the REPL with
`quartz`, pass a Scheme file for a script, or use `quartz -c FORM`.
The interpreter is embedded and built with native extension loading disabled.

```scheme
(run "ls" "-l")
(cd "/tmp")
(install "console")
(install "./Console.gem")
(remove "console")
(gem "install" "org.gnome.console" "48.0.1")
```

`run` forwards literal arguments and returns the command's exit status.
To return a command status from a script, pass it to `quit`, as in
`(quit (run "true"))`. The gem commands use the same gem manager and signed
remote as the desktop. The preview keeps Bash as its login shell while
the quartz shell is available as a command.

The native shell can launch an interactive Bash session or run scripts
through the [Bash subsystem](https://github.com/quartz-os-org/bash-subsystem).

[quartz project index](https://github.com/quartz-os-org/quartz)
