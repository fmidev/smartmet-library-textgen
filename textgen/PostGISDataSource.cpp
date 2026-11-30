#include "PostGISDataSource.h"
#include <memory>

#ifdef UNIX

#include <boost/algorithm/string/replace.hpp>
#include <macgyver/Exception.h>
#include <cpl_error.h>
#include <ogrsf_frmts.h>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace BrainStorm
{
bool PostGISDataSource::readData(const postgis_identifier& postGISIdentifier,
                                 std::string& log_message)
{
  try
  {
    return readData(postGISIdentifier.postGISHost,
                    postGISIdentifier.postGISPort,
                    postGISIdentifier.postGISDatabase,
                    postGISIdentifier.postGISUsername,
                    postGISIdentifier.postGISPassword,
                    postGISIdentifier.postGISSchema,
                    postGISIdentifier.postGISTable,
                    postGISIdentifier.postGISField,
                    postGISIdentifier.postGISClientEncoding,
                    log_message);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

namespace
{
using pointmap_t = std::map<std::string, std::pair<double, double>>;
using svgmap_t = std::map<std::string, std::string>;

// The value of the field with the given name, or an empty string
std::string find_area_name(OGRFeature& theFeature,
                           OGRFeatureDefn& theDefn,
                           const std::string& fieldname)
{
  std::string area_name;
  int iField = 0;
  for (iField = 0; iField < theDefn.GetFieldCount(); iField++)
  {
    OGRFieldDefn* pFieldDefn = theDefn.GetFieldDefn(iField);

    if (fieldname == pFieldDefn->GetNameRef())
    {
      area_name = theFeature.GetFieldAsString(iField);
      break;
    }
  }
  return area_name;
}

// Store a polygon or a multipolygon as an SVG path
void add_polygon(svgmap_t& polygonmap,
                 const std::string& area_name,
                 OGRGeometry* pGeometry,
                 OGRwkbGeometryType geometryType)
{
  string svg_string;
  if (geometryType == wkbMultiPolygon)
  {
    auto* pMultiPolygon = reinterpret_cast<OGRMultiPolygon*>(pGeometry);
    char* wkt_buffer(nullptr);
    pMultiPolygon->exportToWkt(&wkt_buffer);
    svg_string.append(wkt_buffer);
    CPLFree(wkt_buffer);
    //	if(area_name.compare("Finland") == 0)
    // cout << "RAWMULTIPOLYGON: " << svg_string << '\n';
  }
  else
  {
    auto* pPolygon = reinterpret_cast<OGRPolygon*>(pGeometry);

    char* wkt_buffer(nullptr);
    pPolygon->exportToWkt(&wkt_buffer);
    svg_string.append(wkt_buffer);
    CPLFree(wkt_buffer);
    // cout << "RAWPOLYGON: " << svg_string << '\n';
  }

  boost::algorithm::replace_all(svg_string, "MULTIPOLYGON ", "");
  boost::algorithm::replace_all(svg_string, "POLYGON ", "");
  boost::algorithm::replace_all(svg_string, "),(", " Z M ");
  boost::algorithm::replace_all(svg_string, ",", " L ");
  boost::algorithm::replace_all(svg_string, "(", "");
  boost::algorithm::replace_all(svg_string, ")", "");
  svg_string.insert(0, "\"M ");
  svg_string.append(" Z\"\n");

  // cout << "POLYGON in SVG format: " << svg_string << '\n';
  if (polygonmap.find(area_name) != polygonmap.end())
    polygonmap[area_name] = svg_string;
  else
    polygonmap.insert(make_pair(area_name, svg_string));
}

// Store a linestring or a multilinestring as an SVG path, appending to previous parts
void add_line(svgmap_t& linemap,
              const std::string& area_name,
              OGRGeometry* pGeometry,
              OGRwkbGeometryType geometryType)
{
  string svg_string;
  if (geometryType == wkbMultiLineString)
  {
    auto* pMultiLine = reinterpret_cast<OGRMultiLineString*>(pGeometry);

    char* wkt_buffer(nullptr);
    pMultiLine->exportToWkt(&wkt_buffer);
    svg_string.append(wkt_buffer);
    CPLFree(wkt_buffer);
  }
  else
  {
    auto* pLine = reinterpret_cast<OGRLineString*>(pGeometry);

    char* wkt_buffer(nullptr);
    pLine->exportToWkt(&wkt_buffer);
    svg_string.append(wkt_buffer);
    CPLFree(wkt_buffer);
    //	cout << "LINESTRING: " << svg_string << '\n';
  }

  boost::algorithm::replace_all(svg_string, "MULTILINESTRING ", "");
  boost::algorithm::replace_all(svg_string, "LINESTRING ", "");
  boost::algorithm::replace_all(svg_string, "))((", ",");
  boost::algorithm::replace_all(svg_string, ",", " L ");
  boost::algorithm::replace_all(svg_string, "(", "");
  boost::algorithm::replace_all(svg_string, ")", "");
  svg_string.append(" \"\n");

  if (linemap.find(area_name) != linemap.end())
  {
    string previous_part(linemap[area_name]);
    boost::algorithm::replace_all(previous_part, " \"", " ");
    boost::algorithm::replace_all(previous_part, " \n", " ");
    //						boost::algorithm::replace_all(previous_part,
    //"M", "L");
    svg_string = (previous_part + "L " + svg_string);
  }
  else
  {
    svg_string.insert(0, "\"M ");
  }

  // cout << "LINE in SVG format: " << svg_string << '\n';
  if (linemap.find(area_name) != linemap.end())
    linemap[area_name] = svg_string;
  else
    linemap.insert(make_pair(area_name, svg_string));
}

// Store a point, polygon or line geometry, other geometries are ignored
void add_geometry(pointmap_t& pointmap,
                  svgmap_t& polygonmap,
                  svgmap_t& linemap,
                  const std::string& area_name,
                  OGRGeometry* pGeometry,
                  OGRwkbGeometryType geometryType)
{
  if (geometryType == wkbPoint)
  {
    auto* pPoint = reinterpret_cast<OGRPoint*>(pGeometry);
    if (pointmap.find(area_name) != pointmap.end())
      pointmap[area_name] = make_pair(pPoint->getX(), pPoint->getY());
    else
      pointmap.insert(make_pair(area_name, make_pair(pPoint->getX(), pPoint->getY())));
  }
  else if (geometryType == wkbMultiPolygon || geometryType == wkbPolygon)
    add_polygon(polygonmap, area_name, pGeometry, geometryType);
  else if (geometryType == wkbMultiLineString || geometryType == wkbLineString)
    add_line(linemap, area_name, pGeometry, geometryType);
  else
  {
    // no other geometries handled
  }
}
}  // namespace

bool PostGISDataSource::readData(const std::string& host,
                                 const std::string& port,
                                 const std::string& dbname,
                                 const std::string& user,
                                 const std::string& password,
                                 const std::string& schema,
                                 const std::string& table,
                                 const std::string& fieldname,
                                 const std::string& client_encoding,
                                 std::string& log_message)
{
  try
  {
    std::string queryparameter(host + port + dbname + schema + table + fieldname + client_encoding);
    if (queryparametermap.find(queryparameter) != queryparametermap.end())
      return true;

    std::stringstream connection_ss;

    connection_ss << "PG:host='" << host << "' port='" << port << "' dbname='" << dbname
                  << "' user='" << user << "' password='" << password << "'";

    OGRRegisterAll();

    /*
    OGRSFDriverRegistrar* reg = OGRSFDriverRegistrar::GetRegistrar();

    if(reg)
      {
            cout << "GetDriverCount(): " << reg->GetDriverCount() << '\n';
            for(int i = 0; i < reg->GetDriverCount(); i++)
              {
                    cout << reg->GetDriver(i)->GetName() << '\n';
              }

            OGRDataSource* pDS =
    reg->GetDriverByName("PostgreSQL")->Open(connection_ss.str().c_str(), FALSE);

            if(pDS)
              cout << "OK\n";
            else
              cout << "NOK\n";
      }
    */

#if GDAL_VERSION_MAJOR < 2
    OGRDataSource* pDS = OGRSFDriverRegistrar::Open(connection_ss.str().c_str(), FALSE);
#else
    auto* pDriver = GetGDALDriverManager()->GetDriverByName("PostgreSQL");
    GDALOpenInfo info(connection_ss.str().c_str(), GA_ReadOnly);
    CPLErrorReset();
    std::unique_ptr<GDALDataset> pDS{pDriver->pfnOpen(&info)};
#endif

    if (!pDS)
    {
      // The connection string is not printed, it contains the password
      throw std::runtime_error("Error: failed to open PostGIS database '" + dbname + "' at '" +
                               host + "': " + CPLGetLastErrorMsg());
    }

    std::string sqlstmt("SET CLIENT_ENCODING TO '" + client_encoding + "'");
    pDS->ExecuteSQL(sqlstmt.c_str(), nullptr, nullptr);

    std::stringstream schema_table_ss;

    schema_table_ss << schema << "." << table;

    OGRLayer* pLayer = pDS->GetLayerByName(schema_table_ss.str().c_str());

    if (pLayer == nullptr)
    {
      throw std::runtime_error("Error: OGRDataSource::GetLayerByName(" + schema_table_ss.str() +
                               ") failed: " + CPLGetLastErrorMsg());
    }

    // get spatial reference
    const OGRSpatialReference* pLayerSRS = pLayer->GetSpatialRef();
    OGRCoordinateTransformation* pCoordinateTransform(nullptr);
    OGRSpatialReference targetTransformSRS;
    if (pLayerSRS)
    {
      /*
      int UTMZone(0);
      UTMZone = pLayerSRS->GetUTMZone();
      cout << "UTMZone: " << UTMZone << '\n';
      cout << "IsGeographic: " << pLayerSRS->IsGeographic() << '\n';
      cout << "IsProjected: " << pLayerSRS->IsProjected() << '\n';
      char* wkt_buffer(0);
      pLayerSRS->exportToPrettyWkt(&wkt_buffer);
      cout <<  wkt_buffer << '\n';
      CPLFree(wkt_buffer);
      */

      // set WGS84 coordinate system
      targetTransformSRS.SetWellKnownGeogCS("WGS84");

      // create transformation object
      pCoordinateTransform = OGRCreateCoordinateTransformation(pLayerSRS, &targetTransformSRS);
    }

    OGRFeature* pFeature(nullptr);
    pLayer->ResetReading();

    while ((pFeature = pLayer->GetNextFeature()) != nullptr)
    {
      OGRFeatureDefn* pFDefn = pLayer->GetLayerDefn();

      // find name for the area
      std::string area_name = find_area_name(*pFeature, *pFDefn, fieldname);

      if (area_name.empty())
      {
        log_message = "field " + fieldname + " not found for the feature " + pFDefn->GetName();
        OGRFeature::DestroyFeature(pFeature);
        continue;
      }

      // get geometry
      OGRGeometry* pGeometry(pFeature->GetGeometryRef());

      if (pGeometry)
      {
        if (pLayerSRS && pCoordinateTransform)
        {
          // transform the coordinates to wgs84
          if (OGRERR_NONE != pGeometry->transform(pCoordinateTransform))
            log_message = std::string("pGeometry->transform() failed: ") + CPLGetLastErrorMsg();
        }

        // wkbFlatten-macro uses old-style cast
        //				OGRwkbGeometryType
        // geometryType(wkbFlatten(pGeometry->getGeometryType()));
        auto geometryType =
            static_cast<OGRwkbGeometryType>(pGeometry->getGeometryType() & (~wkb25DBit));

        add_geometry(pointmap, polygonmap, linemap, area_name, pGeometry, geometryType);
      }
      // destroy feature
      OGRFeature::DestroyFeature(pFeature);
    }

    delete pCoordinateTransform;

    // in the end destroy data source
#if GDAL_VERSION_MAJOR < 2
    OGRDataSource::DestroyDataSource(pDS);
#endif

    queryparametermap.insert(make_pair(queryparameter, 1));
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("host", host)
        .addParameter("port", port)
        .addParameter("dbname", dbname)
        .addParameter("schema", schema)
        .addParameter("table", table)
        .addParameter("fieldname", fieldname);
  }

  return true;
}

std::string PostGISDataSource::getSVGPath(const std::string& name) const
{
  try
  {
    if (polygonmap.find(name) != polygonmap.end())
      return polygonmap.at(name);
    if (linemap.find(name) != linemap.end())
      return linemap.at(name);
    return "";
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed").addParameter("name", name);
  }
}

std::pair<double, double> PostGISDataSource::getPoint(const std::string& name) const
{
  try
  {
    if (pointmap.find(name) != pointmap.end())
      return pointmap.at(name);
    return make_pair(32700.0, 32700.0);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed").addParameter("name", name);
  }
}

PostGISDataSource::GDALData* PostGISDataSource::connect(const std::string& host,
                                                        const std::string& port,
                                                        const std::string& dbname,
                                                        const std::string& user,
                                                        const std::string& password)
{
  try
  {
    OGRRegisterAll();

#if GDAL_VERSION_MAJOR < 2
    auto* pDriver(OGRSFDriverRegistrar::GetRegistrar()->GetDriverByName("PostgreSQL"));
#else
    auto* pDriver = GetGDALDriverManager()->GetDriverByName("PostgreSQL");
#endif

    if (!pDriver)
    {
      throw std::runtime_error("Error: PostgreSQL driver not found!");
    }

    std::stringstream ss;

    ss << "PG:host='" << host << "' port='" << port << "' dbname='" << dbname << "' user='" << user
       << "' password='" << password << "'";

#if GDAL_VERSION_MAJOR < 2
    return pDriver->Open(ss.str().c_str());
#else
    GDALOpenInfo info(ss.str().c_str(), GA_ReadOnly);
    return pDriver->pfnOpen(&info);
#endif
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("host", host)
        .addParameter("port", port)
        .addParameter("dbname", dbname)
        .addParameter("user", user);
  }
}

bool PostGISDataSource::geoObjectExists(const std::string& name) const
{
  try
  {
    return (isPolygon(name) || isLine(name) || isPoint(name));
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed").addParameter("name", name);
  }
}

std::list<string> PostGISDataSource::areaNames() const
{
  try
  {
    std::list<string> return_list;
    using polygonmap_t = std::map<std::string, std::string>;
    using pointmap_t = std::map<std::string, std::pair<double, double>>;

    for (const polygonmap_t::value_type& vt : polygonmap)
    {
      return_list.push_back(vt.first);
    }
    for (const pointmap_t::value_type& vt : pointmap)
    {
      return_list.push_back(vt.first);
    }

    return return_list;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

}  // namespace BrainStorm
#endif  // UNIX
