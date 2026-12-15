using System.Numerics;

namespace Task2;

internal static class RayTracer
{
    private const float RayOffset = RayTracingConstants.Epsilon;
    private const int MaximumRecursionDepth = 10;

    public static ColorRgb Trace(
        Scene scene,
        Ray incomingRay,
        int recursionDepth = 0)
    {
        if (!scene.FindClosest(
            incomingRay,
            RayOffset,
            float.PositiveInfinity,
            out var intersectionInfo))
        {
            return new ColorRgb(0.012f, 0.014f, 0.018f);
        }

        var surfaceColor = ShadeSurface(
            scene,
            intersectionInfo,
            incomingRay);

        if (recursionDepth >= MaximumRecursionDepth)
            return surfaceColor;

        var material = intersectionInfo.Material;

        var reflectionCoefficient = material.Reflection;
        var transparencyCoefficient = material.Transparency;

        var localColorCoefficient = MathF.Max(
            0f,
            1f - reflectionCoefficient - transparencyCoefficient);

        var finalColor = surfaceColor * localColorCoefficient;

        // Отражение
        if (reflectionCoefficient > 0f)
        {
            var reflectionDirection = Vector3.Normalize(
                Vector3.Reflect(
                    incomingRay.Direction,
                    intersectionInfo.Normal));

            var reflectionRay = new Ray(
                intersectionInfo.Point + intersectionInfo.Normal * RayOffset,
                reflectionDirection);

            finalColor += Trace(
                scene,
                reflectionRay,
                recursionDepth + 1) * reflectionCoefficient;
        }

        // Преломление
        if (transparencyCoefficient > 0f)
        {
            var refractionRatio = intersectionInfo.FrontFace
                ? 1f / material.RefractiveIndex
                : material.RefractiveIndex;

            if (TryRefract(
                incomingRay.Direction,
                intersectionInfo.Normal,
                refractionRatio,
                out var refractionDirection))
            {
                var refractionRay = new Ray(
                    intersectionInfo.Point - intersectionInfo.Normal * RayOffset,
                    refractionDirection);

                var transmittedColor = Trace(
                    scene,
                    refractionRay,
                    recursionDepth + 1);

                var transmissionTint = ColorRgb.Lerp(
                    ColorRgb.White,
                    material.Color,
                    0.12f);

                finalColor += transmittedColor
                    * transmissionTint
                    * transparencyCoefficient;
            }
            else
            {
                // Полное внутреннее отражение
                var reflectionDirection = Vector3.Normalize(
                    Vector3.Reflect(
                        incomingRay.Direction,
                        intersectionInfo.Normal));

                var reflectionRay = new Ray(
                    intersectionInfo.Point + intersectionInfo.Normal * RayOffset,
                    reflectionDirection);

                finalColor += Trace(
                    scene,
                    reflectionRay,
                    recursionDepth + 1) * transparencyCoefficient;
            }
        }

        return finalColor;
    }

    private static ColorRgb ShadeSurface(
        Scene scene,
        HitInfo intersectionInfo,
        Ray incomingRay)
    {
        var material = intersectionInfo.Material;

        var resultColor = material.Color * 0.045f;
        var viewDirection = -incomingRay.Direction;

        foreach (var lightSource in scene.Lights)
        {
            if (!lightSource.Enabled)
                continue;

            var vectorToLight = lightSource.Position - intersectionInfo.Point;
            var lightDistance = vectorToLight.Length();

            if (lightDistance <= RayOffset)
                continue;

            var directionToLight = vectorToLight / lightDistance;

            var diffuseIntensity = MathF.Max(
                0f,
                Vector3.Dot(intersectionInfo.Normal, directionToLight));

            if (diffuseIntensity <= 0f)
                continue;

            var lightVisibility = scene.GetLightVisibility(
                intersectionInfo.Point + intersectionInfo.Normal * RayOffset,
                directionToLight,
                lightDistance - RayOffset);

            if (lightVisibility <= 0f)
                continue;

            var distanceAttenuation = lightSource.Intensity /
                (1f + 0.018f * lightDistance * lightDistance);

            var diffuseColor = material.Color * diffuseIntensity;

            var reflectedLightDirection = Vector3.Reflect(
                -directionToLight,
                intersectionInfo.Normal);

            var specularIntensity = MathF.Pow(
                MathF.Max(
                    0f,
                    Vector3.Dot(viewDirection, reflectedLightDirection)),
                material.Shininess) * material.Specular;

            var specularColor = ColorRgb.White * specularIntensity;

            resultColor += (diffuseColor + specularColor)
                * distanceAttenuation
                * lightVisibility;
        }

        return resultColor;
    }

    private static bool TryRefract(
        Vector3 incidentDirection,
        Vector3 surfaceNormal,
        float refractionRatio,
        out Vector3 refractionDirection)
    {
        var cosineIncidentAngle = MathF.Min(
            Vector3.Dot(-incidentDirection, surfaceNormal),
            1f);

        var perpendicularComponent = refractionRatio *
            (incidentDirection + cosineIncidentAngle * surfaceNormal);

        var parallelComponentLengthSquared =
            1f - perpendicularComponent.LengthSquared();

        if (parallelComponentLengthSquared < 0f)
        {
            refractionDirection = default;
            return false;
        }

        var parallelComponent =
            -MathF.Sqrt(parallelComponentLengthSquared) * surfaceNormal;

        refractionDirection = Vector3.Normalize(
            perpendicularComponent + parallelComponent);

        return true;
    }
}