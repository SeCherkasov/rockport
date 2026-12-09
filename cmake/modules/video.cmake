# video game module: explicit translation units.

# buffers
target_sources(nfsmw_decomp PRIVATE
    src/game/video/buffers/clampplane.cpp
    src/game/video/buffers/filterplane.cpp
    src/game/video/buffers/makestreambuffer.cpp
    src/game/video/buffers/planescalers.cpp
    src/game/video/buffers/planescalersimd.cpp
    src/game/video/buffers/video_plane_scaler.cpp
)

# decoder
target_sources(nfsmw_decomp PRIVATE
    src/game/video/decoder/decodebit.cpp
    src/game/video/decoder/decodeblock.cpp
    src/game/video/decoder/decodeframe.cpp
    src/game/video/decoder/decodeinto.cpp
    src/game/video/decoder/decodemacroblock.cpp
    src/game/video/decoder/decodepair.cpp
    src/game/video/decoder/decoderawbitthis.cpp
    src/game/video/decoder/decoderroutines.cpp
    src/game/video/decoder/decodertables.cpp
    src/game/video/decoder/decodestickpair.cpp
    src/game/video/decoder/decodesymbol.cpp
    src/game/video/decoder/decodetoken.cpp
    src/game/video/decoder/emithuffmancodes.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/video/legacy/addnode.cpp
    src/game/video/legacy/addnoise.cpp
    src/game/video/legacy/addnoise2.cpp
    src/game/video/legacy/bandedges.cpp
    src/game/video/legacy/bandfilter.cpp
    src/game/video/legacy/bandfilterhigh.cpp
    src/game/video/legacy/bandfilterhighsse.cpp
    src/game/video/legacy/bandfilterlow.cpp
    src/game/video/legacy/bandfiltermmx.cpp
    src/game/video/legacy/bandfiltermodesmmx.cpp
    src/game/video/legacy/bandfiltersse.cpp
    src/game/video/legacy/bigendian.cpp
    src/game/video/legacy/bitcursor.cpp
    src/game/video/legacy/bitfield.cpp
    src/game/video/legacy/bitpeek.cpp
    src/game/video/legacy/bitreader.cpp
    src/game/video/legacy/blockedgeshigh.cpp
    src/game/video/legacy/blockedgeslow.cpp
    src/game/video/legacy/blockreconstruct.cpp
    src/game/video/legacy/blockroutines.cpp
    src/game/video/legacy/blockspreadtable.cpp
    src/game/video/legacy/buildfiltertable.cpp
    src/game/video/legacy/buildinverse.cpp
    src/game/video/legacy/buildscreenpanels.cpp
    src/game/video/legacy/cacheflush.cpp
    src/game/video/legacy/centrepicture.cpp
    src/game/video/legacy/codecadvance.cpp
    src/game/video/legacy/codecleaves.cpp
    src/game/video/legacy/codecrings.cpp
    src/game/video/legacy/codecs.cpp
    src/game/video/decoder/colour_tables.cpp
    src/game/video/decoder/frame_parameters.cpp
    src/game/video/legacy/codecs2.cpp
    src/game/video/legacy/codecsetup.cpp
    src/game/video/legacy/codecslots.cpp
    src/game/video/legacy/codecslots2.cpp
    src/game/video/legacy/codecstatics.cpp
    src/game/video/legacy/codecstatics2.cpp
    src/game/video/legacy/colourrows.cpp
    src/game/video/legacy/colourrows2.cpp
    src/game/video/legacy/colourwords.cpp
    src/game/video/legacy/columnscalersimd.cpp
    src/game/video/legacy/copypicture.cpp
    src/game/video/legacy/cpufeatures.cpp
    src/game/video/legacy/cpufeatures2.cpp
    src/game/video/legacy/dconly.cpp
    src/game/video/legacy/defaults.cpp
    src/game/video/legacy/dumpgrid.cpp
    src/game/video/legacy/edgefiltermmx.cpp
    src/game/video/legacy/edgefiltersimd.cpp
    src/game/video/legacy/edgefiltersimd2.cpp
    src/game/video/legacy/edsubtitletable.cpp
    src/game/video/legacy/emit.cpp
    src/game/video/legacy/emptyslots.cpp
    src/game/video/legacy/fillconstants.cpp
    src/game/video/legacy/fillrecord.cpp
    src/game/video/legacy/filteredge.cpp
    src/game/video/legacy/filterprediction.cpp
    src/game/video/legacy/filterresponse.cpp
    src/game/video/legacy/filterrowedgeadaptive.cpp
    src/game/video/legacy/gatherbytes.cpp
    src/game/video/legacy/gdiimports.cpp
    src/game/video/legacy/gdiimports2.cpp
    src/game/video/legacy/huffcoeffs.cpp
    src/game/video/legacy/hufftree.cpp
    src/game/video/legacy/inversetransform.cpp
    src/game/video/legacy/inversetransformmmx.cpp
    src/game/video/legacy/inversetransformsse2.cpp
    src/game/video/subtitles/subtitle_field_parser.cpp
    src/game/video/subtitles/subtitle_timeline.cpp
    src/game/video/legacy/layoutpasses.cpp
    src/game/video/legacy/lib14helpers.cpp
    src/game/video/legacy/lib15helpers.cpp
    src/game/video/legacy/matchcolumn.cpp
    src/game/video/legacy/matchcolumn2.cpp
    src/game/video/legacy/measureclock.cpp
    src/game/video/legacy/multiplyintoblock.cpp
    src/game/video/legacy/pickneighbourpair.cpp
    src/game/video/legacy/postfilterinter.cpp
    src/game/video/legacy/postfilterprog.cpp
    src/game/video/legacy/predictblock.cpp
    src/game/video/legacy/predictblock2.cpp
    src/game/video/legacy/predictfields.cpp
    src/game/video/legacy/predictscratch.cpp
    src/game/video/legacy/predictsimd.cpp
    src/game/video/legacy/predictsimd2.cpp
    src/game/video/legacy/predictwide.cpp
    src/game/video/legacy/printoverlay.cpp
    src/game/video/legacy/quantise.cpp
    src/game/video/legacy/quantrefresh.cpp
    src/game/video/legacy/rcmpalloc.cpp
    src/game/video/legacy/rcmpsourcepump.cpp
    src/game/video/legacy/reconstructsimd.cpp
    src/game/video/legacy/releaseheld.cpp
    src/game/video/legacy/releaseheld2.cpp
    src/game/video/legacy/report.cpp
    src/game/video/legacy/reportvideo.cpp
    src/game/video/legacy/rowfilter.cpp
    src/game/video/legacy/rowfilter2.cpp
    src/game/video/legacy/runpasses.cpp
    src/game/video/legacy/scanorder.cpp
    src/game/video/legacy/setlimit.cpp
    src/game/video/legacy/setvtablemaybefree.cpp
    src/game/video/legacy/smoothweighted.cpp
    src/game/video/legacy/smoothweightedmmx.cpp
    src/game/video/legacy/smoothweightedsse.cpp
    src/game/video/legacy/smoothweightedsse2.cpp
    src/game/video/legacy/tableorder.cpp
    src/game/video/legacy/transformblock.cpp
    src/game/video/legacy/transformcolumn.cpp
    src/game/video/legacy/transformrow.cpp
    src/game/video/legacy/treesymbol.cpp
    src/game/video/legacy/upsamplecolumn.cpp
    src/game/video/legacy/widenblock.cpp
)

# playback
target_sources(nfsmw_decomp PRIVATE
    src/game/video/playback/decode_timing.cpp
    src/game/video/playback/av_player.cpp
    src/game/video/playback/av_player_first_frame.cpp
    src/game/video/playback/av_player_lifetime.cpp
    src/game/video/playback/av_player_parts.cpp
    src/game/video/playback/movie_catalog.cpp
    src/game/video/playback/movie_player.cpp
    src/game/video/playback/avplayerfields.cpp
    src/game/video/playback/blenddispatch.cpp
    src/game/video/vp6/vp6_frame_delivery.cpp
    src/game/video/playback/fetchandblend.cpp
    src/game/video/playback/framepass.cpp
    src/game/video/vp6/vp6_frame_decoder.cpp
    src/game/video/vp6/vp6_frame_storage.cpp
    src/game/video/vp6/vp6_frame_lifetime.cpp
    src/game/video/vp6/vp6_quantizer_tables.cpp
    src/game/video/vp6/vp6_quantizer_lifetime.cpp
    src/game/video/vp6/vp6_quantizer_buffers.cpp
    src/game/video/vp6/vp6_scaler_lifetime.cpp
    src/game/video/vp6/vp6_frame_scratch.cpp
    src/game/video/vp6/vp6_plane_lifetime.cpp
    src/game/video/vp6/vp6_scaler_buffers.cpp
    src/game/video/vp6/vp6_scaler_geometry.cpp
    src/game/video/playback/loopfilterframe.cpp
    src/game/video/playback/madframe.cpp
    src/game/video/playback/mad_frame_pool.cpp
    src/game/video/playback/madframe2.cpp
    src/game/video/playback/movie_stream.cpp
    src/game/video/playback/movie_texture.cpp
    src/game/video/playback/presentvideoframe.cpp
)

# vp6
target_sources(nfsmw_decomp PRIVATE
    src/game/video/vp6/vp6.cpp
    src/game/video/vp6/vp62.cpp
    src/game/video/vp6/vp6alloc.cpp
    src/game/video/vp6/vp6alloc2.cpp
    src/game/video/vp6/vp6block.cpp
    src/game/video/vp6/vp6coeff.cpp
    src/game/video/vp6/vp6context.cpp
    src/game/video/vp6/vp6error.cpp
    src/game/video/vp6/vp6filter.cpp
    src/game/video/vp6/vp6frameheader.cpp
    src/game/video/vp6/vp6frameheader2.cpp
    src/game/video/vp6/vp6platform.cpp
    src/game/video/vp6/vp6settings.cpp
)

# streams
target_sources(nfsmw_decomp PRIVATE
    src/game/video/streams/video_chunk_channel.cpp
)

list(APPEND nfs_data_sources
    src/game/video/original_data/bss.cpp
    src/game/video/original_data/data.cpp
    src/game/video/original_data/rdata.cpp
)
