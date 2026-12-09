# Portable recipe metadata only; native driver caches retain exact UUID validation.
set(nfs_pipeline_recipe_seed vulkan-000010de-00002783-7e825d6d10c98daa29be9f02323ab683.bin.recipes)
set(nfs_pipeline_recipe_aliases
    "${nfs_pipeline_recipe_seed}"
    vulkan-000010de-00002783-7e825d6d10c98daa2788924b55b54f2e.bin.recipes
    vulkan-000010de-00002783-8630c1e8656103276bc2fae2be177ece.bin.recipes)
foreach(nfs_pipeline_recipe_name IN LISTS nfs_pipeline_recipe_aliases)
    set(nfs_pipeline_recipe_staged "${CMAKE_BINARY_DIR}/assets/pipeline-recipes/v4/${nfs_pipeline_recipe_name}")
    configure_file("${CMAKE_SOURCE_DIR}/assets/vulkan-recipes/v4/${nfs_pipeline_recipe_seed}"
        "${nfs_pipeline_recipe_staged}" COPYONLY)
    install(FILES "${nfs_pipeline_recipe_staged}" DESTINATION assets/pipeline-recipes/v4
        COMPONENT PipelineRecipeSeeds)
endforeach()
