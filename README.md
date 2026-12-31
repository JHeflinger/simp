<h1 align="center">
    <picture>
      <img height="300px" style="margin: 0; padding: 0" src="logo.png">
    </picture>
</h1>

[SIMP IMPORTER](https://github.com/JHeflinger/simp) - A simple importer system for glsl development
=======================================================

## INFO

Simp is a small import system for glsl management. All it does is analyze .import files, extract definitions, and import them into glsl files, so you can keep shared definitions in one central, easily modifiable file!
> NOTE: Simp is not a commercial product, and was mainly built for my personal use. If you try to break it, it may just break! Use at your own risk!

## STATUS

Simp is currently experimental! It supports just very basic utility and parsing. It builds for Linux, Windows, and even MacOS.

## REQUIREMENTS

All Simp requires is gcc installed and ready to use on your path. Beyond that, you're good to go!

## BUILDING

There is no official builder for Simp, it's all in one singular C file! Compile that into an executable however you wish! With gcc, it's as simple as `gcc simp.c`

## HOW TO USE

Simp takes in either 1 or 2 arguments. It can be run in either of the following formats:

```
./simp -v # outputs the version number
```

or

```
./simp <input directory> <output directory> <OPTIONAL output artifact directory> # compiles and expands imports from the input directory to the output directory. If an additional output directory is specified, it outputs CPU-side synced artifact headers there.
```

And that's it! To define imports, create a file ending in .import and define exports in the following structure:

```
export <name> {
    // your expanded code here
}
```

for example:

```
export RayDefinition {
    struct Ray {
        vec3 position;
        vec3 direction;
    }
}
```

Then to use them in your shader code, use the following format:

```
#import <name>
```

for example:

```
#import RayDefinition
```

