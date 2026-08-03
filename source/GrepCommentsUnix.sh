#!/bin/bash
dir=$(pwd)
> $dir/ExtractedComments.txt
for filename in $dir/*.*; do
    cat $filename | egrep -n '@todo' >> $dir/ExtractedComments.txt
done
