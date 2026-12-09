/* Keep historical data labels available for comparison. The linker honors
   each input section's own alignment; fields share their owning record. */
SECTIONS
{
    .nfs_data :
    {
        KEEP(*(SORT_NONE(.odata$*)))
        KEEP(*(SORT_NONE(.obss$*)))
    }
    .nfs_rdata :
    {
        KEEP(*(SORT_NONE(.ordata$*)))
    }
}
INSERT AFTER .data;
