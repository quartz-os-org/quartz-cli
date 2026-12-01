# quartz CLI

This repository owns the quartz system command and interactive Scheme
shell. [TinyScheme](https://github.com/quartz-os-org/tinyscheme) is the
selected interpreter for the native shell.
Both clients use the same interfaces and authorization path for system
configuration and deployment. The reference build runs its existing
Guile entry point from `quartz-system` on the build host.

The first shell milestone is an embedded REPL that launches an external
command with an explicit argument list and returns its exit status. Follow
with pipelines and one call through libquartz. Keep native bindings small
and disable TinyScheme's dynamic extension loader in the base build.

The native shell can launch an interactive Bash session or run scripts
through the [Bash subsystem](https://github.com/quartz-os-org/bash-subsystem).

[quartz project index](https://github.com/quartz-os-org/quartz)
