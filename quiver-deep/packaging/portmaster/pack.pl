#!/usr/bin/perl
# One atomic game update, without an editor import or a .godot cache.
# Godot 4.1.3 core/io/pck_packer.cpp, unencrypted PCK v2, alignment 4.
use strict;
use warnings;
use Digest::MD5 qw(md5);
use FindBin;

chdir "$FindBin::Bin/../.." or die $!;
-d 'game' && !-l 'game' or die "Unsafe game directory\n";
my @files = qw(project.godot main.tscn main.gd art.gd controls.gd dungeon.gd run.gd boss.gd save.gd);
my ($index, $data) = ('', '');
for my $file (@files) {
    my $path = "game/$file";
    !-l $path && -f $path && -s $path or die "Missing or unsafe $path\n";
    open my $fh, '<:raw', $path or die "$path: $!";
    local $/;
    my $bytes = <$fh>;
    length($bytes) == -s $fh or die "Short read: $path\n";
    my $name = "res://$file";
    $name .= "\0" x (-length($name) % 4);
    $index .= pack('V/a* Q< Q< a16 V', $name, length($data), length($bytes), md5($bytes), 0);
    $data .= $bytes . "\0" x (-length($bytes) % 4);
}
print pack('a4 V5 Q< x64 V', 'GDPC', 2, 4, 1, 3, 0, 100 + length($index), scalar @files), $index, $data
    or die "Cannot write pack: $!";
close STDOUT or die $!;
